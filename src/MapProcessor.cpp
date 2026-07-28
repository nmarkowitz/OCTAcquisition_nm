#include "MapProcessor.h"
#include <QDebug>
#include "surface_finder/SurfaceFind.h"
#include "nifti1.h"
#include "nifti1_io.h"
#include <QElapsedTimer>
#include "SurfaceFind2.h"

#ifndef PI
#define PI  3.1415926585
#define M_PI PI
#endif

inline float atan2_approximation1(float y, float x)
{
    //http://pubs.opengroup.org/onlinepubs/009695399/functions/atan2.html
    //Volkan SALMA

    const float ONEQTR_PI = M_PI / 4.0;
    const float THRQTR_PI = 3.0 * M_PI / 4.0;
    float r, angle;
    float abs_y = fabs(y) + 1e-10f;      // kludge to prevent 0/0 condition
    if ( x < 0.0f )
    {
        r = (x + abs_y) / (abs_y - x);
        angle = THRQTR_PI;
    }
    else
    {
        r = (x - abs_y) / (x + abs_y);
        angle = ONEQTR_PI;
    }
    angle += (0.1963f * r * r - 0.9817f) * r;
    if ( y < 0.0f )
        return( -angle );     // negate if in quad III or IV
    else
        return( angle );


}

#define PI_FLOAT     3.14159265f
#define PIBY2_FLOAT  1.5707963f
// |error| < 0.005
inline float atan2_approximation2( float y, float x )
{
    if ( x == 0.0f )
    {
        if ( y > 0.0f ) return PIBY2_FLOAT;
        if ( y == 0.0f ) return 0.0f;
        return -PIBY2_FLOAT;
    }
    float atan;
    float z = y/x;
    if ( fabs( z ) < 1.0f )
    {
        atan = z/(1.0f + 0.28f*z*z);
        if ( x < 0.0f )
        {
            if ( y < 0.0f ) return atan - PI_FLOAT;
            return atan + PI_FLOAT;
        }
    }
    else
    {
        atan = PIBY2_FLOAT - z/(z*z + 0.28f);
        if ( y < 0.0f ) return atan - PI_FLOAT;
    }
    return atan;
}

MapProcessor::MapProcessor(QObject *parent) : QObject(parent),
    m_dataAIP(NULL), m_dataMIP(NULL), m_dataOrientation(NULL), m_dataRetardance(NULL), m_dataFocus(NULL),
    m_dataSurfaceFinding(NULL), m_dataCropped3D(NULL), m_dataCropped3DFocus(NULL)
{
    connect(this, SIGNAL(FrameDataReady(int)), SLOT(ProcessFrame(int)), Qt::QueuedConnection);
    connect(this, SIGNAL(MapSavingRequested()), SLOT(DoWriteProcessedMaps()));
}

MapProcessor::~MapProcessor()
{
    Release();
}

void MapProcessor::Allocate(int nx, int ny, int nz, int data_size)
{
    if (true) // (m_buffers.isEmpty() || nx != m_nX || ny != m_nFrames || nz != m_nZ || data_size != m_nDataSize)
    {
        Release();
        m_nX = nx;
        m_nFrames = ny;
        m_nZ = nz;
        m_nCounter = 0;;
        m_nDataSize = data_size;
        for (int i = 0; i < m_nFrames; i++)
        {
            m_buffers << (new float[data_size]);
        }
        qlonglong nsize = nx * ny;
        m_dataAIP = new float[nsize];
        m_dataMIP = new float[nsize];
        m_dataOrientation = new float[nsize];
        m_dataRetardance = new float[nsize];
        m_dataFocus = new float[nsize];
        if (m_bSaveSurfaceFinding)
            m_dataSurfaceFinding = new float[nsize];
        if (m_bSaveCropped3DVolume)
        {
            m_nCropped3DSize = nsize * m_nSurfaceFindingDepth * (m_bOutputComplex ? (m_bDualSource?4:2) : 1);
            m_dataCropped3D = new float[m_nCropped3DSize];
        }
    }
}

void MapProcessor::Release()
{
    foreach (float* p, m_buffers)
        delete[] p;
    m_buffers.clear();

    if (m_dataAIP)
    {
        delete[] m_dataAIP;
        m_dataAIP = NULL;
    }
    if (m_dataMIP)
    {
        delete[] m_dataMIP;
        m_dataMIP = NULL;
    }
    if (m_dataOrientation)
    {
        delete[] m_dataOrientation;
        m_dataOrientation = NULL;
    }
    if (m_dataRetardance)
    {
        delete[] m_dataRetardance;
        m_dataRetardance = NULL;
    }
    if (m_dataFocus)
    {
        delete[] m_dataFocus;
        m_dataFocus = NULL;
    }
    if (m_dataSurfaceFinding)
    {
        delete[] m_dataSurfaceFinding;
        m_dataSurfaceFinding = NULL;
    }
    if (m_dataCropped3D)
    {
        delete[] m_dataCropped3D;
        m_dataCropped3D = NULL;
    }

    if (m_dataCropped3DFocus)
    {
        delete[] m_dataCropped3DFocus;
        m_dataCropped3DFocus = NULL;
    }

    foreach (float* p, m_listAIP)
        delete[] p;
    m_listAIP.clear();

    foreach (float* p, m_listMIP)
        delete[] p;
    m_listMIP.clear();
}

void MapProcessor::FillFrame(int nframe, const float *data)
{
    memcpy(m_buffers[nframe], data, sizeof(float)*m_nDataSize);
    emit FrameDataReady(nframe);
}

void MapProcessor::WriteProcessedMaps()
{
    emit MapSavingRequested();
}

void MapProcessor::DoWriteProcessedMaps()
{
    QStringList filenames;
    QString fn = m_strFilename;
    fn.replace(".nii", "_aip.nii");
    NiftiHeader h;
    m_mapWriter.InitializeHeader(&h, NIFTI_FTYPE_NIFTI1_1);
    h.datatype = DT_FLOAT;
    h.dim[0] = 3;
    h.dim[1] = m_nX;
    h.dim[2] = m_nFrames;
    h.dim[3] = 1;
    h.pixdim[0] = 3;
    h.pixdim[1] = m_niftiHeader.pixdim[1];
    h.pixdim[2] = m_niftiHeader.pixdim[3];
    h.pixdim[3] = m_niftiHeader.pixdim[2];
    if (!m_mapWriter.Open(qPrintable(fn), h))
    {
        emit Error("Can not open file to save");
        qDebug() << "Can not open file to save AIP map";
    }
    else
    {
        m_mapWriter.WriteDataBlock(m_dataAIP, m_nX*m_nFrames*sizeof(float));
        m_mapWriter.Close();
        filenames << fn;
    }
    fn = m_strFilename;
    fn.replace(".nii", "_mip.nii");
    if (!m_mapWriter.Open(qPrintable(fn), h))
    {
        emit Error("Can not open file to save");
        qDebug() << "Can not open file to save MIP map";
    }
    else
    {
        m_mapWriter.WriteDataBlock(m_dataMIP, m_nX*m_nFrames*sizeof(float));
        m_mapWriter.Close();
        filenames << fn;
    }

    if (m_bDualSource)
    {
        fn = m_strFilename;
        fn.replace(".nii", "_retardance.nii");
        if (!m_mapWriter.Open(qPrintable(fn), h))
        {
            emit Error("Can not open file to save");
            qDebug() << "Can not open file to save retardance map";
        }
        else
        {
            m_mapWriter.WriteDataBlock(m_dataRetardance, m_nX*m_nFrames*sizeof(float));
            m_mapWriter.Close();
            filenames << fn;
        }

        fn = m_strFilename;
        fn.replace(".nii", "_orientation.nii");
        if (!m_mapWriter.Open(qPrintable(fn), h))
        {
            emit Error("Can not open file to save");
            qDebug() << "Can not open file to save retardance map";
        }
        else
        {
            m_mapWriter.WriteDataBlock(m_dataOrientation, m_nX*m_nFrames*sizeof(float));
            m_mapWriter.Close();
            filenames << fn;
        }
    }

    if (m_bSaveSurfaceFinding)
    {
        fn = m_strFilename;
        fn.replace(".nii", "_surface_finding.nii");
        if (!m_mapWriter.Open(qPrintable(fn), h))
        {
            emit Error("Can not open file to save");
            qDebug() << "Can not open file to save surface finding map";
        }
        else
        {
            m_mapWriter.WriteDataBlock(m_dataSurfaceFinding, m_nX*m_nFrames*sizeof(float));
            m_mapWriter.Close();
            filenames << fn;
        }
    }

    if (m_bSaveMultipleLayers)
    {
        h.dim[3] = m_nNumberOfLayers;
        h.pixdim[3] = m_nLayerDepth*h.pixdim[1];
        fn = m_strFilename;
        fn.replace(".nii", QString("_aip%1.nii").arg(m_nNumberOfLayers));
        if (!m_mapWriter.Open(qPrintable(fn), h))
        {
            emit Error("Can not open file to save");
            qDebug() << "Can not open file to save AIP map";
        }
        else
        {
            for (int i = 0; i < m_nNumberOfLayers; i++)
            {
                m_mapWriter.WriteDataBlock(m_listAIP[i], m_nX*m_nFrames*sizeof(float));
            }
            m_mapWriter.Close();
            filenames << fn;
        }

        if (m_nLayerDepth > 1)
        {
            fn = m_strFilename;
            fn.replace(".nii", QString("_mip%1.nii").arg(m_nNumberOfLayers));
            if (!m_mapWriter.Open(qPrintable(fn), h))
            {
                emit Error("Can not open file to save");
                qDebug() << "Can not open file to save MIP map";
            }
            else
            {
                for (int i = 0; i < m_nNumberOfLayers; i++)
                {
                    m_mapWriter.WriteDataBlock(m_listMIP[i], m_nX*m_nFrames*sizeof(float));
                }
                m_mapWriter.Close();
                filenames << fn;
            }
        }
    }

    if (m_bSaveCropped3DVolume)
    {
        h.dim[3] = m_nSurfaceFindingDepth;
        h.dim[1] = m_nX * (m_bOutputComplex?(m_bDualSource?4:2):1);
        fn = m_strFilename;
        fn.replace(".nii", "_cropped.nii");
        if (!m_mapWriter.Open(qPrintable(fn), h))
        {
            emit Error("Can not open file to save");
            qDebug() << "Can not open file to save cropped volume";
        }
        else
        {
            m_mapWriter.WriteDataBlock(m_dataCropped3D, m_nCropped3DSize*sizeof(float));
            m_mapWriter.Close();
            filenames << fn;
        }
    }

    if (m_bSaveCropped3DFocusVolume || m_bSaveCropped3DFixedVolume)
    {
        h.dim[3] = m_nFocusDepth;
        h.dim[1] = m_nX * (m_bOutputComplex?(m_bDualSource?4:2):1);
        fn = m_strFilename;
        if (m_bSaveCropped3DFocusVolume)
            fn.replace(".nii", "_cropped_focus.nii");
        else
            fn.replace(".nii", "_cropped_fixed.nii");
        if (!m_mapWriter.Open(qPrintable(fn), h))
        {
            emit Error("Can not open file to save");
            qDebug() << "Can not open file to save cropped focus volume";
        }
        else
        {
            m_mapWriter.WriteDataBlock(m_dataCropped3DFocus, m_nCropped3DFocusSize*sizeof(float));
            m_mapWriter.Close();
            filenames << fn;
        }
    }

    if (!filenames.isEmpty())
        emit MapsSaved(filenames, m_scanId);
}

void MapProcessor::ProcessFrame(int nFrame)
{
    QElapsedTimer timer;
    timer.start();
    qlonglong datasize = m_bDualSource?(m_nDataSize/(m_bOutputCombinedOnly?5:7)):m_nDataSize;
    int zSize = m_nZ/2;
    float* p = m_buffers[nFrame];
    float* surface = NULL;
    int nEnd = zSize-50, nStart = nEnd-300;
    int nOffset = -m_nSurfaceFindingOffset;
    int nDepth = m_nSurfaceFindingDepth;
    qlonglong nSliceDataSize = m_nX*m_nFrames*(m_bOutputComplex ? (m_bDualSource?4:2) : 1);
    if (m_bUseSurfaceFinding)
    {
        surface = new float[m_nX];
        int refine_range = property("SecondAngle").toBool()?100:250;
        if (m_bDualSource)
        //    FindSurface2DMultiValued(p+m_nX*zSize, surface, m_nX, zSize, 50, zSize-400);
            SurfaceFind2D(p, surface, m_nX, zSize, 10, 700, refine_range);
        else
        //    FindSurface2DMultiValued(p, surface, m_nX, zSize, 50, zSize-400);
            SurfaceFind2D(p, surface, m_nX, zSize, 10, 700, refine_range);

        // comment following line to turn off surface finding display
            // emit SurfaceFindingDataAvailable(surface, m_nX, nOffset, nDepth);
            emit SurfaceFindingDataAvailable(surface, m_nX, 0, nDepth);

//                            for (int i = 0; i < m_nX; i++)
//                            {
//                            //    qDebug() << surface[i];
//                                if (surface[i] >= 0 && surface[i] < zSize)
//                                {
//                                    p[i + m_nX*((int)surface[i]+nOffset)] = 1000;
//                                    p[i + m_nX*((int)surface[i]+nOffset-nDepth)] = 1000;
//                                }
//                            }
    }
    for (int i = 0; i < m_nX; i++)
    {
        double dmax = -1e10;
        double dmean = 0;
        if (m_bUseSurfaceFinding)
        {
            if (surface[i] >= 0 && surface[i] < zSize)
                nEnd = (int)surface[i]+nOffset;
            else
                nEnd = zSize-50;
            nStart = qMax(0, nEnd-nDepth);            
            if (nEnd > zSize)
                nEnd = zSize-1;
            if (m_bSaveSurfaceFinding)
                m_dataSurfaceFinding[nFrame*m_nX+i] = surface[i];
        }
//        if (nStart <= 0 || nEnd >= 1000)
//            qDebug() << nStart << nEnd;
        for (int k = nStart; k < nEnd; k++)
        {
            double dval = p[k*m_nX + i];
            if (dmax < dval)
                dmax = dval;
            dmean += dval;
            if (m_bSaveCropped3DVolume)
            {
                if (m_bOutputComplex)
                {
                    if (m_bDualSource)
                    {
                        int offset = (m_bOutputCombinedOnly?1:3)*datasize;
                        m_dataCropped3D[nSliceDataSize*(k-nStart) + nFrame*m_nX*4+i] = p[k*m_nX + i + offset];
                        m_dataCropped3D[nSliceDataSize*(k-nStart) + nFrame*m_nX*4+m_nX+i] = p[k*m_nX + i + offset + datasize];
                        m_dataCropped3D[nSliceDataSize*(k-nStart) + nFrame*m_nX*4+m_nX*2+i] = p[k*m_nX + i + offset + datasize*2];
                        m_dataCropped3D[nSliceDataSize*(k-nStart) + nFrame*m_nX*4+m_nX*3+i] = p[k*m_nX + i + offset + datasize*3];
                    }
                    else
                    {
                        m_dataCropped3D[nSliceDataSize*(k-nStart) + nFrame*m_nX*2+i] = p[k*m_nX + i + m_nDataSize/3];
                        m_dataCropped3D[nSliceDataSize*(k-nStart) + nFrame*m_nX*2+m_nX+i] = p[k*m_nX + i + 2*m_nDataSize/3];
                    }
                }
                else
                    m_dataCropped3D[nSliceDataSize*(k-nStart) + nFrame*m_nX+i] = dval;
            }
        }
        dmean /= (nEnd-nStart);
        m_dataAIP[nFrame*m_nX+i] = dmean;
        m_dataMIP[nFrame*m_nX+i] = dmax;
    }

    if (m_bDualSource)
    {
        // output retardance and orientation map
        int offset = (m_bOutputCombinedOnly?1:3)*datasize;
        float* p1 = (float*)(p + offset);
        float* p2 = (float*)(p + offset + 2*datasize);
        for (int i = 0; i < m_nX; i++)
        {
            double dmean = 0;
            if (m_bUseSurfaceFinding)
            {
                if (surface[i] >= 0 && surface[i] < zSize)
                    nEnd = (int)surface[i]+nOffset;
                else
                    nEnd = zSize-50;
                nStart = qMax(0, nEnd-nDepth);
                if (nEnd > zSize)
                    nEnd = zSize-1;
            }
            for (int k = nStart; k < nEnd; k++)
            {
                double abs1 = sqrt(p1[k*m_nX + i]*p1[k*m_nX + i] + p1[k*m_nX + i + datasize]*p1[k*m_nX + i + datasize]);
                double abs2 = sqrt(p2[k*m_nX + i]*p2[k*m_nX + i] + p2[k*m_nX + i + datasize]*p2[k*m_nX + i + datasize]);
                double dval;
                dval = atan2_approximation1(abs1, abs2)/PI*180;
                dmean += dval;
            }
            dmean /= (nEnd-nStart);
            m_dataRetardance[nFrame*m_nX+i] = dmean;
        }

        double* line = new double[zSize];
        int stepLength = 5;
        int nbins = 180/stepLength;
        int* bins = new int[nbins];
        double fMin = -90;
        for (int i = 0; i < m_nX; i++)
        {
            if (m_bUseSurfaceFinding)
            {
                if (surface[i] >= 0 && surface[i] < zSize)
                    nEnd = (int)surface[i]+nOffset;
                else
                    nEnd = zSize-50;
                nStart = qMax(0, nEnd-nDepth);
                if (nEnd > zSize)
                    nEnd = zSize-1;
            }
            for (int k = nStart; k < nEnd; k++)
            {
                double phi = atan2_approximation1(p1[k*m_nX + i + datasize], p1[k*m_nX + i]) -
                        atan2_approximation1(p2[k*m_nX + i + datasize], p2[k*m_nX + i]);
                if (phi > PI)
                    phi -= 2*PI;
                else if (phi < -PI)
                    phi += 2*PI;
                line[k] = phi/2/PI*180;
            }

            // compute histogram
            memset(bins, 0, sizeof(int)*nbins);
            for (int k = nStart; k < nEnd; k++)
            {
                int nc = (int)((line[k]-fMin)/stepLength);
                if (nc < 0)
                    nc = 0;
                else if (nc >= nbins)
                    nc = nbins-1;
                bins[nc]++;
            }
            // find maximum in histogram
            double dmax = bins[0];
            int nmax = 0;
            for (int k = 1; k < nbins; k++)
            {
                if (bins[k] > dmax)
                {
                    dmax = bins[k];
                    nmax = k;
                }
            }
            m_dataOrientation[nFrame*m_nX+i] = fMin + (nmax+0.5)*stepLength;
        }
        delete[] line;
        delete[] bins;
    }

    if (m_bSaveMultipleLayers)
    {
        float* focus = m_dataFocus + m_nX*nFrame;
        for (int n = 0; n < m_nNumberOfLayers; n++)
        {
            for (int i = 0; i < m_nX; i++)
            {
                double dmax = -1e10;
                double dmean = 0;
                nStart = (zSize-(int)focus[i])+m_nLayerOffset-n*m_nLayerDepth-m_nLayerDepth;
                nStart = qMax(0, nStart);
                nEnd = qMin(zSize, nStart+m_nFocusDepth);
                for (int k = nStart; k < nEnd; k++)
                {
                    double dval = p[k*m_nX + i];
                    if (dmax < dval)
                        dmax = dval;
                    dmean += dval;
                }
                dmean /= (nEnd-nStart);
                m_listAIP[n][nFrame*m_nX+i] = dmean;
                m_listMIP[n][nFrame*m_nX+i] = dmax;
            }
        }
    }

    if (m_bSaveCropped3DFocusVolume || m_bSaveCropped3DFixedVolume)
    {
        float* focus = m_dataFocus + m_nX*nFrame;
        for (int i = 0; i < m_nX; i++)
        {
            if (m_bSaveCropped3DFocusVolume)
                nStart = (zSize-(int)focus[i])+m_nFocusOffset-m_nFocusDepth;
            else
                nStart = m_nFocusOffset;
            nStart = qMax(0, nStart);
            nEnd = qMin(zSize, nStart+m_nFocusDepth);
        //    if (i == 100)
        //    qDebug() << focus[i] << nStart << nEnd;
            for (int k = nStart; k < nEnd; k++)
            {
                if (m_bOutputComplex)
                {
                    if (m_bDualSource)
                    {
                        int offset = (m_bOutputCombinedOnly?1:3)*datasize;
                        m_dataCropped3DFocus[nSliceDataSize*(k-nStart) + nFrame*m_nX*4+i] = p[k*m_nX + i + offset];
                        m_dataCropped3DFocus[nSliceDataSize*(k-nStart) + nFrame*m_nX*4+m_nX+i] = p[k*m_nX + i + offset + datasize];
                        m_dataCropped3DFocus[nSliceDataSize*(k-nStart) + nFrame*m_nX*4+m_nX*2+i] = p[k*m_nX + i + offset + datasize*2];
                        m_dataCropped3DFocus[nSliceDataSize*(k-nStart) + nFrame*m_nX*4+m_nX*3+i] = p[k*m_nX + i + offset + datasize*3];
                    }
                    else
                    {
                        m_dataCropped3DFocus[nSliceDataSize*(k-nStart) + nFrame*m_nX*2+i] = p[k*m_nX + i + m_nDataSize/3];
                        m_dataCropped3DFocus[nSliceDataSize*(k-nStart) + nFrame*m_nX*2+m_nX+i] = p[k*m_nX + i + 2*m_nDataSize/3];
                    }
                }
                else
                    m_dataCropped3DFocus[nSliceDataSize*(k-nStart) + nFrame*m_nX+i] = p[k*m_nX + i];
            }
        }
    }

    if (surface)
        delete[] surface;

    delete[] p;
    m_buffers[nFrame] = NULL;

//    qDebug() << "Frame" << nFrame << "processed time:" << timer.elapsed()/1000.0 << "s";
    m_nCounter++;
    if (m_nCounter >= m_nFrames)
    {
        // Save and emit finish signal
        qDebug() << "******* to save map" << m_scanId;
        WriteProcessedMaps();
        emit VolumeProcessed(m_scanId);
    }
}

void MapProcessor::SetFocusSettings(const QVariantMap &map, float* focus_data)
{
    m_bSaveMultipleLayers = (map["SaveMultiLayerMaps"].toBool() && !map["OutputFocus"].toBool());
    m_nLayerOffset = map["FocusLayerOffset"].toInt();
    m_nNumberOfLayers = map["FocusLayerCount"].toInt();
    m_nLayerDepth = map["FocusLayerDepth"].toInt();
    m_bSaveCropped3DFocusVolume = map["SaveCroppedVolumeFocus"].toBool();
    m_nFocusDepth = map["FocusDepth"].toInt();
    m_nFocusOffset = map["FocusOffset"].toInt();
    m_bSaveCropped3DFixedVolume = map["SaveCroppedVolumeFixed"].toBool();
    if (m_bSaveCropped3DFixedVolume)
    {
        m_nFocusDepth = map["FixedDepth"].toInt();
        m_nFocusOffset = map["FixedOffset"].toInt();
    }
    if (m_bSaveMultipleLayers || m_bSaveCropped3DFocusVolume)
    {
        int nsize = m_nX * m_nFrames;
        if (focus_data) // should alwasy be true
            memcpy(m_dataFocus, focus_data, sizeof(float)*nsize);

        if (m_bSaveMultipleLayers)
        {
            if (!m_listAIP.isEmpty() || !m_listMIP.isEmpty())
                qDebug() << "***** should not happen! ******";
            for (int i = 0; i < m_nNumberOfLayers; i++)
            {
                m_listAIP << new float[nsize];
                m_listMIP << new float[nsize];
            }
        }
        if (m_bSaveCropped3DFocusVolume)
        {
            m_nCropped3DFocusSize = ((qlonglong)m_nX) * m_nFrames * m_nFocusDepth * (m_bOutputComplex ? (m_bDualSource?4:2) : 1);
            m_dataCropped3DFocus = new float[m_nCropped3DFocusSize];
        }
    }
    else if (m_bSaveCropped3DFixedVolume)
    {
        m_nCropped3DFocusSize = ((qlonglong)m_nX) * m_nFrames * m_nFocusDepth * (m_bOutputComplex ? (m_bDualSource?4:2) : 1);
        m_dataCropped3DFocus = new float[m_nCropped3DFocusSize];
    }
}
