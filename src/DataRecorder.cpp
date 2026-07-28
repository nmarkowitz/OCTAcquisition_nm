#include "DataRecorder.h"
#include <QTemporaryDir>
#include <QDebug>
#include "nifti1.h"
#include "nifti1_io.h"
#include <QFile>
#include "Global.h"
#include <QFileInfo>
#include <math.h>
#include <QMutexLocker>
#include "surface_finder/SurfaceFind.h"
#include "MapProcessor.h"
#include <QMutexLocker>
#include <QDateTime>
#include "DataProcessor.h"
#include "VolumeReader.h"

DataRecorder::DataRecorder(QObject *parent) : QObject(parent),
    m_bRecording(false),
    m_bCropping(false),
    m_nFrameCount(0),
    m_nFrameTarget(0),
    m_bRawData(false),
    m_bSave12BitRaw(false),
    m_nStartFrame(-1),
    m_bEmitStopSignal(true),
    m_bDualSource(false),
    m_nVolumeDataSize(0),
    m_bOutputComplex(false),
    m_nAScanRepeats(1),
    m_nBScanRepeats(1),
    m_bOutput2DMapOnly(false),
    m_bUseSurfaceFinding(true),
    m_nSurfaceFindingOffset(15),
    m_nSurfaceFindingDepth(70),
    m_dataFocus(NULL),
    m_dataFocus2(NULL)
{
    connect(this, SIGNAL(StopRequested()), SLOT(DoClose()));
    for (int i = 0; i < PROCESSOR_THREAD_NUM; i++)
        m_threadMapProcessor[i].start();
}

DataRecorder::~DataRecorder()
{
    Stop();
    for (int i = 0; i < PROCESSOR_THREAD_NUM; i++)
    {
        m_threadMapProcessor[i].quit();
        m_threadMapProcessor[i].wait();
    }
    ClearMapProcessors();
    if (m_dataFocus)
        delete[] m_dataFocus;
    m_dataFocus = NULL;
    if (m_dataFocus2)
        delete[] m_dataFocus2;
    m_dataFocus2 = NULL;
}

void DataRecorder::ClearMapProcessors()
{
    QList<qlonglong> keys = m_mapProcessors.keys();
    foreach (qlonglong n, keys)
        m_mapProcessors[n]->deleteLater();
    m_mapProcessors.clear();
}

void LoadRawNifti(const QString& fn, int nBytes, void* buffer)
{
    FILE* fp = fopen(qPrintable(fn), "rb");
    if (fp)
    {
        fseek(fp, 352, SEEK_SET);
        fread(buffer, nBytes, 1, fp);
        fclose(fp);
    }
}

void DataRecorder::Start()
{
    if (!m_bOutput2DMapOnly || m_bRawData)
    {
        bool bSuccess = false;
        if (m_bRawData && m_bSave12BitRaw)
            bSuccess = m_raw12BitWriter.Open(qPrintable(m_strFilename), m_nSizeX*m_nSizeZ*(m_bDualSource?2:1), m_nFrameTarget);
        else
        {
            bSuccess = m_niftiWriter.Open(qPrintable(m_strFilename), m_niftiHeader);
            // if (m_bOutputFocus)
            // {

            // }
        }
        if (!bSuccess)
        {
            Stop();
            emit Error("Can not open file to save");
            qDebug() << "Can not open file to save";
            return;
        }
    }
    if (!m_bRawData && m_bSaveCroppedByFocus)
    {
        QString fn = (m_bSecondAngle?"e://focus2nd.nii":"e://focus.nii");
        if (QFile::exists(fn))
        {
            float* focus = NULL;
            if (!m_bSecondAngle && !m_dataFocus)
            {
                focus = m_dataFocus = new float[m_nSizeX*m_niftiHeader.dim[3]];
            }
            else if (m_bSecondAngle && !m_dataFocus2)
            {
                focus = m_dataFocus2 = new float[m_nSizeX*m_niftiHeader.dim[3]];
            }
            if (focus)
            {
                LoadRawNifti(fn, sizeof(float)*m_nSizeX*m_niftiHeader.dim[3], focus);
            }
        }
    }
    m_nFrameCount = 0;
    m_bRecording = true;
}

void DataRecorder::Stop()
{
    if (m_niftiWriter.IsOpen())
    {
        NiftiHeader h;
        m_niftiWriter.GetHeader(&h);
        h.dim[3] = m_nFrameCount;
        m_niftiWriter.UpdateHeader(h);

//        if (m_nAScanRepeats == 1 && m_nBScanRepeats == 1)
//        {
//            NiftiHeader h;
//            m_niftiWriter.GetHeader(&h);
//            h.dim[3] = m_nFrameCount;
//            m_niftiWriter.UpdateHeader(h);
//        }
//        //    m_niftiWriter.Close();
        emit StopRequested();
    }
    else if (m_raw12BitWriter.IsOpen())
    {
        emit StopRequested();
    }
    if (m_bOutputFocus && !m_bRawData)
    {
        float* focus = m_bSecondAngle?m_dataFocus2:m_dataFocus;
        DataProcessor ps;
        ps.FocusFittingOnY(focus, m_nSizeX, m_niftiHeader.dim[3], focus);
        m_niftiWriter.UpdateSliceData(focus, 1, 0);
        // save the focus
        NiftiWriter w;
        NiftiHeader h2 = m_niftiHeader;
        h2.dim[0] = 2;
        h2.dim[1] = m_nSizeX;
        h2.dim[2] = h2.dim[3];
        h2.dim[3] = 1;
        QString fn; // Global::mSettingsGeneral["DatasetFolder"].toString() + (m_bSecondAngle?"/focus2nd.nii":"/focus.nii");
        fn = (m_bSecondAngle?"e://focus2nd.nii":"e://focus.nii");
        fn.replace("/", "\\");
        w.Open(qPrintable(fn), h2);
        w.WriteDataBlock(focus, h2.dim[1]*h2.dim[2]*sizeof(float), 0);
        w.Close();
        qDebug() << fn;
    }
    m_bRecording = false;
}

void DataRecorder::DoClose()
{
    m_niftiWriter.Close();
    m_raw12BitWriter.Close();
}

//void DataRecorder::WriteProcessedMaps()
//{
//    if (m_nAScanRepeats > 1 || m_nBScanRepeats > 1)
//        return;

//    QStringList filenames;
//    QString fn = m_strFilename;
//    fn.replace(".nii", "_aip.nii");
//    NiftiHeader h;
//    m_mapWriter.InitializeHeader(&h, NIFTI_FTYPE_NIFTI1_1);
//    h.datatype = DT_FLOAT;
//    h.dim[0] = 3;
//    h.dim[1] = m_nSizeX;
//    h.dim[2] = m_nFrameCount;
//    h.dim[3] = 1;
//    h.pixdim[0] = 3;
//    h.pixdim[1] = m_niftiHeader.pixdim[1];
//    h.pixdim[2] = m_niftiHeader.pixdim[3];
//    h.pixdim[3] = m_niftiHeader.pixdim[2];
//    if (!m_mapWriter.Open(qPrintable(fn), h))
//    {
//        emit Error("Can not open file to save");
//        qDebug() << "Can not open file to save AIP map";
//    }
//    else
//    {
//        m_mapWriter.WriteDataBlock(m_dataAIP, m_nSizeX*m_nFrameCount*sizeof(float));
//        m_mapWriter.Close();
//        filenames << fn;
//    }
//    fn = m_strFilename;
//    fn.replace(".nii", "_mip.nii");
//    if (!m_mapWriter.Open(qPrintable(fn), h))
//    {
//        emit Error("Can not open file to save");
//        qDebug() << "Can not open file to save MIP map";
//    }
//    else
//    {
//        m_mapWriter.WriteDataBlock(m_dataMIP, m_nSizeX*m_nFrameCount*sizeof(float));
//        m_mapWriter.Close();
//        filenames << fn;
//    }

//    if (m_bDualSource)
//    {
//        fn = m_strFilename;
//        fn.replace(".nii", "_retardance.nii");
//        if (!m_mapWriter.Open(qPrintable(fn), h))
//        {
//            emit Error("Can not open file to save");
//            qDebug() << "Can not open file to save retardance map";
//        }
//        else
//        {
//            m_mapWriter.WriteDataBlock(m_dataRetardance, m_nSizeX*m_nFrameCount*sizeof(float));
//            m_mapWriter.Close();
//            filenames << fn;
//        }

//        fn = m_strFilename;
//        fn.replace(".nii", "_orientation.nii");
//        if (!m_mapWriter.Open(qPrintable(fn), h))
//        {
//            emit Error("Can not open file to save");
//            qDebug() << "Can not open file to save retardance map";
//        }
//        else
//        {
//            m_mapWriter.WriteDataBlock(m_dataOrientation, m_nSizeX*m_nFrameCount*sizeof(float));
//            m_mapWriter.Close();
//            filenames << fn;
//        }
//    }
//    if (!filenames.isEmpty())
//        emit MapsSaved(filenames);
//}

void DataRecorder::OnSourceDataAvailable(const qint16* buffer, int nSize, int frame_number, qlonglong scan_id)
{
//    if (frame_number > 600)
//        qDebug() << "raw " << frame_number;
    if (frame_number >= m_nStartFrame)
    {
        if (m_nFrameTarget <= 0 || (frame_number-m_nStartFrame) < m_nFrameTarget)
            WriteFrame((const char*)buffer, nSize*sizeof(qint16), frame_number-m_nStartFrame);
    }
}

void DataRecorder::FillBuffer(const float *data, int data_size, int frame_number, qlonglong scan_id, bool second_angle)
{
    static qlonglong ncounter = 0;
    QMutexLocker locker(&m_mutex);
    if (!m_mapProcessors.contains(scan_id))
    {
        MapProcessor* mp = new MapProcessor;
        mp->moveToThread(&(m_threadMapProcessor[(ncounter++)%PROCESSOR_THREAD_NUM]));
        mp->m_bOutputCombinedOnly = m_bOutputCombinedOnly;
        mp->m_bUseSurfaceFinding = m_bUseSurfaceFinding;
        mp->m_nSurfaceFindingDepth = m_nSurfaceFindingDepth;
        mp->m_nSurfaceFindingOffset = m_nSurfaceFindingOffset;
        mp->m_bSaveSurfaceFinding = m_bSaveSurfaceFinding;
        mp->m_bSaveCropped3DVolume = m_bSaveCropped3DVolume;
        mp->m_bOutputComplex = m_bOutputComplex;
        mp->m_bDualSource = m_bDualSource;
        // Call allocate AFTER above settings
        mp->Allocate(m_nSizeX, m_nFrameTarget, m_nSizeZ, data_size);
        connect(mp, SIGNAL(VolumeProcessed(qlonglong)), SLOT(OnVolumeProcessed(qlonglong)), Qt::QueuedConnection);
        connect(mp, SIGNAL(Error(QString)), SIGNAL(Error(QString)));
        connect(mp, SIGNAL(MapsSaved(QStringList,qlonglong)), SIGNAL(MapsSaved(QStringList)));
        connect(mp, SIGNAL(MapsSaved(QStringList,qlonglong)), SLOT(OnMapSaved(QStringList,qlonglong))); //, Qt::QueuedConnection);
        connect(mp, SIGNAL(SurfaceFindingDataAvailable(const float*,int,int,int)), SIGNAL(SurfaceFindingDataAvailable(const float*,int,int,int)));
        m_mapProcessors[scan_id] = mp;
        mp->m_scanId = scan_id;
        mp->m_strFilename = m_strFilename;
        mp->m_niftiHeader = m_niftiHeader;
        // call this last:
        mp->SetFocusSettings(m_mapDatasetInfo, m_bSecondAngle?m_dataFocus2:m_dataFocus);
        mp->setProperty("SecondAngle", second_angle);
        qDebug() << "active map processors:" << m_mapProcessors.count();
    }
    MapProcessor* mp = m_mapProcessors[scan_id];

    mp->FillFrame(frame_number-m_nStartFrame, data);
}

void DataRecorder::OnVolumeProcessed(qlonglong scan_id)
{  
    // put processor to write queue
    QMutexLocker locker(&m_mutex);
    if (m_mapProcessors.contains(scan_id))
    {
        // m_processorWriteQueue << m_mapProcessors[scan_id];
        // if (m_processorWriteQueue.size() == 1)
        //     ProcessMapWriteQueue();
        m_mapProcessors[scan_id]->deleteLater();
        m_mapProcessors.remove(scan_id);
    }
}

void DataRecorder::ProcessMapWriteQueue()
{
    if (!m_processorWriteQueue.isEmpty())
    {
        MapProcessor* mp = m_processorWriteQueue.first();
        mp->WriteProcessedMaps();
    }
}

void DataRecorder::OnMapSaved(const QStringList &filenames, qlonglong scan_id)
{
    Q_UNUSED(filenames);

    QMutexLocker locker(&m_mutex);
    // release the processor
    if (m_mapProcessors.contains(scan_id))
    {
        m_processorWriteQueue.removeOne(m_mapProcessors[scan_id]);
        ProcessMapWriteQueue();

        m_mapProcessors[scan_id]->deleteLater();
        m_mapProcessors.remove(scan_id);
        qDebug() << "************** map saved" << scan_id << "left" << m_processorWriteQueue.size(); // << QDateTime::currentDateTime();
    }
}

void DataRecorder::OnProcessedDataAvailable(const float *buffer, int nSize, int frame_number, qlonglong scan_id, bool second_angle)
{
//    qDebug() << "processed" << frame_number << m_nStartFrame;
    if (frame_number >= m_nStartFrame)
    {
        int nBlocks = (m_bOutputCombinedOnly?5:7);
        qlonglong datasize = m_bDualSource?(nSize/nBlocks):nSize;
    //    qDebug() << datasize;
//        if (m_nBScanRepeats > 1)
//            datasize /= m_nBScanRepeats;
        if (m_nFrameTarget <= 0 || (frame_number-m_nStartFrame) < m_nFrameTarget)
        {
            // buffer data
            if (Global::ptr()->GetScanMode() == Global::Mode3D && !m_bRawData)
            {
                FillBuffer(buffer, nSize, frame_number, scan_id, second_angle);
            }

            if (m_bOutputComplex)
            {
                datasize = m_bDualSource?(4*nSize/nBlocks):(2*nSize/3);
                int offset = m_bDualSource?(3*nSize/nBlocks):(nSize/3);
                WriteFrame((const char*)(buffer + offset), datasize*sizeof(float), frame_number - m_nStartFrame);
            }
            else
            {
                if (Global::ptr()->GetScanMode() != Global::Mode3D)
                    datasize = m_bDualSource?(nSize/3):nSize;
                WriteFrame((const char*)(buffer), datasize*sizeof(float), frame_number - m_nStartFrame);
            }
            //    qDebug() << frame_number << "saved";
        }
    }
}

void DataRecorder::WriteFrame(const char* buffer, int nFrameSizeInBytes, int nframe)
{
    if (!m_bRecording)
        return;

    if (m_bCropping)
    {
        // int length = m_nCropX1-m_nCropX0+1;
        // for (int i = m_nCropY0; i <= m_nCropY1; i++)
        // {
        //   m_niftiWriter.WriteDataBlock(buffer + (i*m_nSizeX+m_nCropX0)*bytesPerPixel, bytesPerPixel*length);
        // }
    }
    else
    {
        if (!m_bOutput2DMapOnly || m_bRawData)
        {
            if (m_bRawData && m_bSave12BitRaw)
                m_raw12BitWriter.WriteFrameData(buffer, nframe);
            else
                m_niftiWriter.WriteDataBlock(buffer, nFrameSizeInBytes, nframe);
        }

        if (m_bOutputFocus)
            memcpy((m_bSecondAngle?m_dataFocus2:m_dataFocus) + nframe*m_nSizeX, buffer, sizeof(float)*m_nSizeX);
    }
    m_nFrameCount++;

    if (m_nFrameTarget > 0 && m_nFrameCount >= m_nFrameTarget)
    {    
        // if (m_bOutput2DMapOnly)
        //     QThread::msleep(1000);

        Stop();

        if (!m_bRawData && Global::ptr()->GetScanMode() == Global::Mode3D) // && !m_bOutputComplex)
        {
            emit Processed3DDataSaved(m_strFilename);
        }
        if (m_bEmitStopSignal)
            emit Stopped();
        if (m_bRawData)
            emit RawDataSaved(m_strFilename);
    }
}

void DataRecorder::SetDataInfo(const QVariantMap &map)
{
    int nScanMode = Global::ptr()->GetScanMode();
    m_bCropping = map.contains("Cropping");
    m_bRawData = map["RawData"].toBool();
    m_bSave12BitRaw = map["Save12BitRaw"].toBool();
    m_bOutputFocus = (!m_bRawData && map["OutputFocus"].toBool());
    m_nSizeX = map["SizeX"].toInt();
    m_nAScanRepeats = map["AScanAveraging"].toInt();
    if (m_nAScanRepeats > 1)
        m_nSizeX = m_nAScanRepeats;
    if (map["BScanAveraging"].toInt() > 1)
        m_nBScanRepeats = map["BScanAveraging"].toInt();
    else
        m_nBScanRepeats = 1;
//    if (m_nBScanRepeats > 1 && m_bRawData)
//        m_nSizeX *= m_nBScanRepeats;
    m_nSizeZ = map["SizeZ"].toInt();
    m_strFilename = map["Filename"].toString();
    m_bDualSource = map["DualSource"].toBool();
    m_bOutputCombinedOnly = map["OutputCombinedOnly"].toBool();
    m_bEmitStopSignal = true;
    if (nScanMode == Global::Mode3D)
        m_bEmitStopSignal = map["AutoStop3D"].toBool();

    m_bOutputComplex = map["SaveComplexData"].toBool();
    m_bSaveCropped3DVolume = map["SaveCroppedVolume"].toBool();
    m_bOutput2DMapOnly = false;
    if (nScanMode == Global::Mode3D)
        m_bOutput2DMapOnly = map["Save2DMapOnly"].toBool();

    m_bSaveCroppedByFocus = map["SaveCroppedVolumeFocus"].toBool();
    if (m_bSaveCropped3DVolume || m_bSaveCroppedByFocus || map["SaveCroppedVolumeFixed"].toBool())
        m_bOutput2DMapOnly = true;

    m_bSecondAngle = map["SecondAngle"].toBool();

    m_nFrameTarget = map["FrameTarget"].toInt();
    if (nScanMode == Global::Mode3D)
    {
        m_nFrameTarget = map["SizeY"].toInt()*m_nBScanRepeats;
        if (m_nAScanRepeats > 1){
            m_nFrameTarget = map["SizeY"].toInt()*map["SizeX"].toInt();
        }
    }

    m_bUseSurfaceFinding = map["UseSurfaceFinding"].toBool();
    m_nSurfaceFindingDepth = map["SurfaceFindingDepth"].toInt();
    m_nSurfaceFindingOffset = map["SurfaceFindingOffset"].toInt();
    m_bSaveSurfaceFinding = map["SaveSurfaceFinding"].toBool();

    m_niftiWriter.InitializeHeader(&m_niftiHeader, NIFTI_FTYPE_NIFTI1_1);
    m_niftiHeader.datatype = m_bRawData?DT_UINT16:DT_FLOAT;
    m_niftiHeader.dim[0] = 3;
    m_niftiHeader.dim[1] = m_bRawData?m_nSizeZ:m_nSizeX;
    m_niftiHeader.dim[2] = m_bRawData?m_nSizeX:(m_nSizeZ/2);
    m_niftiHeader.dim[3] = m_nFrameTarget;
    m_niftiHeader.dim[4] = 1;
    m_niftiHeader.dim[5] = 1;
    if (m_nBScanRepeats > 1)
    {
        m_niftiHeader.dim[0] = 4;
        m_niftiHeader.dim[3] = m_nBScanRepeats;
        m_niftiHeader.dim[4] = map["SizeY"].toInt();
    }
    else if (m_nAScanRepeats > 1)
    {
        m_niftiHeader.dim[0] = 4;
        m_niftiHeader.dim[3] = map["SizeX"].toInt();;
        m_niftiHeader.dim[4] = map["SizeY"].toInt();
    }
    m_niftiHeader.pixdim[0] = 3;
    m_niftiHeader.pixdim[1] = map["PixelSizeX"].toFloat()/1000;
    m_niftiHeader.pixdim[2] = map["PixelSizeZ"].toFloat()/1000;
    m_niftiHeader.pixdim[3] = (nScanMode == Global::Mode3D?map["PixelSizeY"].toFloat()/1000:m_niftiHeader.pixdim[2]);

    if (!m_bRawData && m_bOutputComplex)
    {
        m_niftiHeader.dim[1] = m_nSizeX*(m_bDualSource?4:2);
    }

    if (m_bCropping)
    {
        qDebug() << "cropping";
        QVariantMap crop = map["Cropping"].toMap();
        m_nCropX0 = crop["CropX0"].toInt();
        m_nCropX1 = crop["CropX1"].toInt();
        m_nCropY0 = crop["CropY0"].toInt();
        m_nCropY1 = crop["CropY1"].toInt();
        m_niftiHeader.dim[1] = m_nCropX1 - m_nCropX0 + 1;
        m_niftiHeader.dim[2] = m_nCropY1 - m_nCropY0 + 1;
    }

    if (m_bOutputFocus)
    {
        if (m_bSecondAngle)
        {
            if (m_dataFocus2)
                delete[] m_dataFocus2;
            m_dataFocus2 = new float[m_nSizeX*m_niftiHeader.dim[3]];
        }
        else
        {
            if (m_dataFocus)
                delete[] m_dataFocus;
            m_dataFocus = new float[m_nSizeX*m_niftiHeader.dim[3]];
        }
    }

    if (nScanMode == Global::Mode3D)
    {
    }

    m_mapDatasetInfo = map;
}

