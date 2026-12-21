#include "VolumeReader.h"
#include <QDebug>
#include <QMutexLocker>
#include <QFile>

VolumeReader::VolumeReader(QObject* parent) : QObject(parent), m_bufferSlice(0), m_nPlane(2), m_nSliceNumber(0)
{
    m_image = NULL;
    connect(this, SIGNAL(ToReadSlice(int,int)), SLOT(ReadSlice(int,int)), Qt::QueuedConnection);
}

VolumeReader::~VolumeReader()
{
    Close();
}

bool VolumeReader::Open(const char *filename)
{
    Close();
    if (!QFile::exists(filename))
        return false;
    m_image = nifti_image_read(filename, 0); // Only read header
    if (m_image)
    {
        NiftiHeader header;
        GetHeader(&header);
        m_nDim[0] = header.dim[1];
        m_nDim[1] = header.dim[2];
        m_nDim[2] = header.dim[3];
        m_dVoxelSize[0] = header.pixdim[1];
        m_dVoxelSize[1] = header.pixdim[2];
        m_dVoxelSize[2] = header.pixdim[3];
        m_nBytePerPixel = header.bitpix/8;
        QList<int> list;
        list << m_nDim[0] << m_nDim[1] << m_nDim[2];
        qSort(list);
        m_bufferSlice = new char[list[1]*list[2]*m_nBytePerPixel];

        FILE* fp = fopen(filename, "rb");
        if (fp)
            fseek(fp, sizeof(NiftiHeader)+4, SEEK_SET);
        for (int i = 0; i < m_nDim[2]; i++)
        {
            char* p = new char[m_nDim[0]*m_nDim[1]*m_nBytePerPixel];
            fread(p, m_nDim[0]*m_nDim[1]*m_nBytePerPixel, 1, fp);
            m_volumeData << p;
        }
        fclose(fp);
    }
    return (m_image != NULL);
}

void VolumeReader::Load(const QString& filename)
{
    emit VolumeLoaded(Open(qPrintable(filename)));
}

void VolumeReader::Close()
{
    if (m_image)
        nifti_image_free(m_image);
    m_image = NULL;

    if (m_bufferSlice)
        delete[] m_bufferSlice;
    m_bufferSlice = NULL;

    if (!m_volumeData.isEmpty())
    {
        for (int i = 0; i < m_volumeData.size(); i++)
            delete[] m_volumeData[i];
        m_volumeData.clear();
    }
}

bool VolumeReader::GetHeader(NiftiHeader *header)
{
    if (m_image)
        *header = nifti_convert_nim2nhdr(m_image);

    return m_image != NULL;
}

void VolumeReader::RequestSlice(int nPlane, int nSliceNumber)
{
    QMutexLocker locker(&m_mutex);
    m_nPlane = nPlane;
    m_nSliceNumber = nSliceNumber;
    if (m_nPlane == 1)
        m_nSliceNumber = m_nDim[1]-nSliceNumber-1;
    emit ToReadSlice(nPlane, m_nSliceNumber);
}

bool VolumeReader::ReadSlice(int nPlane, int nSliceNumber, void* buffer)
{
    if (!buffer && (m_nPlane != nPlane || m_nSliceNumber != nSliceNumber || m_volumeData.isEmpty()))
    {
        return false;
    }
    char* buffer_out = m_bufferSlice;
    if (buffer != NULL)
        buffer_out = (char*)buffer;
//    long long nOffset = 348;
    bool aborted = false;
    if (nPlane == 0)
    {
        int n = 0;
        for (long long i = 0; i < m_nDim[1]; i++)
        {
            for (long long j = 0; j < m_nDim[2]; j++)
            {
                if (m_nPlane != nPlane || m_nSliceNumber != nSliceNumber)
                {
                    aborted = true;
                    break;
                }
//                _fseeki64(m_fp, nOffset+(i*m_nDim[0]+nSliceNumber+m_nDim[1]*m_nDim[0]*j)*m_nBytePerPixel, SEEK_SET);
//                if (fread(buffer_out+n*m_nBytePerPixel, m_nBytePerPixel, 1, m_fp) <= 0)
//                    return false;
                memcpy(buffer_out+n*m_nBytePerPixel, m_volumeData[j]+(i*m_nDim[0]+nSliceNumber)*m_nBytePerPixel, m_nBytePerPixel);
                n++;
            }
            if (aborted)
                break;
        }
    }
    else if (nPlane == 1)
    {
        for (long long i = 0; i < m_nDim[2]; i++)
        {
            if (m_nPlane != nPlane || m_nSliceNumber != nSliceNumber)
            {
                aborted = true;
                break;
            }
//            _fseeki64(m_fp, nOffset+(nSliceNumber*m_nDim[0]+m_nDim[0]*m_nDim[1]*i)*m_nBytePerPixel, SEEK_SET);
//            if (fread(buffer_out+i*m_nDim[0]*m_nBytePerPixel, m_nBytePerPixel, m_nDim[0], m_fp) <= 0)
//                return false;
            memcpy(buffer_out+i*m_nDim[0]*m_nBytePerPixel, m_volumeData[i]+(nSliceNumber*m_nDim[0])*m_nBytePerPixel, m_nDim[0]*m_nBytePerPixel);

        }
    }
    else
    {
//        _fseeki64(m_fp, nOffset + m_nDim[0]*m_nDim[1]*nSliceNumber*m_nBytePerPixel, SEEK_SET);
//        if (fread(buffer_out, m_nBytePerPixel, m_nDim[0]*m_nDim[1], m_fp) <= 0)
//            return false;
        memcpy(buffer_out, m_volumeData[nSliceNumber], m_nDim[0]*m_nDim[1]*m_nBytePerPixel);
    }
    if (!aborted)
        emit SliceDataReady(m_bufferSlice, nPlane, nSliceNumber);
    return true;
}
