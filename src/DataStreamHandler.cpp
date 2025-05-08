#include "DataStreamHandler.h"
#include <QDebug>
#include "Global.h"
#include "DataSource.h"

#define SOURCE_BUFFER_SIZE      2000
#define PROCESSED_BUFFER_SIZE   2000

DataStreamHandler::DataStreamHandler(QObject *parent) : QObject(parent), m_nDataLength(0),
    m_bAllProcessed(false), m_bStopped(false), m_bRawSavingMode(false), m_bDualSource(false), m_nMaxFrame(0)
{
    Reset();
}

DataStreamHandler::~DataStreamHandler()
{
    ReleaseAllBuffers();
}

void DataStreamHandler::Start()
{
    Reset();
    m_bStopped = false;
}

void DataStreamHandler::Stop()
{
    m_bStopped = true;
    m_nSourceFrame = -1;
}

void DataStreamHandler::Reset()
{
    m_nSourceFrame = -1;
    m_nProcessedFrame = -1;
    ReleaseAllBuffers();
}

void DataStreamHandler::SetDataInfo(const QVariantMap& info)
{
    m_bDualSource = info["DualSource"].toBool();
    if (info.value("FrameTarget").toInt() > 0)
        m_nFrameTarget = info["FrameTarget"].toInt();
    else
        m_nFrameTarget = 0;

    m_nMaxFrame = info["SizeY"].toInt();
}

void DataStreamHandler::ReleaseAllBuffers()
{
    for (int i = 0; i < m_bufferSource.size(); i++)
        delete[] m_bufferSource[i];
    m_bufferSource.clear();
    for (int i = 0; i < m_bufferProcessed.size(); i++)
        delete[] m_bufferProcessed[i];
    m_bufferProcessed.clear();
}

void DataStreamHandler::OnSourceDataAvailable(const qint16 *ptr, int nsize, int frame_number, qlonglong scanId)
{
//    qDebug() << frame_number << m_nMaxFrame << scanId << m_bStopped;

    QMutexLocker ml(&m_mutex);
    if (m_bStopped)
        return;

    if (m_nFrameTarget > 0 && frame_number > m_nFrameTarget)
        return;

    m_nSourceFrame = frame_number;
    bool bBufferAvailable = false;
    if (m_bufferSource.size() < SOURCE_BUFFER_SIZE)
    {
        qint16* buffer = new qint16[nsize];
        if (!buffer)
        {
            qDebug() << "can't allocate "; 
        }
        else
        {
            memcpy(buffer, ptr, nsize*sizeof(qint16));
            m_bufferSource << buffer;
            bBufferAvailable = true;
            emit SourceDataBufferReady(buffer, nsize, frame_number, scanId);
        }
    }

    if (!bBufferAvailable)
    {
        qint16* oldest = m_bufferSource[0];
        m_bufferSource.removeAt(0);
        memcpy(oldest, ptr, nsize*sizeof(qint16));
        m_bufferSource << oldest;
        emit SourceDataBufferReady(oldest, nsize, frame_number, scanId);
    }

    DataSource* src = qobject_cast<DataSource*>(sender());
    if (!src || !src->IsFullSpeed())
    {
        emit ProcessingRequested(m_bufferSource.last(), nsize, frame_number, scanId);
    }

    if (frame_number >= m_nMaxFrame-1)
        emit MaxFrameReached();
}

void DataStreamHandler::OnFrameProcessed(const float* ptr, int nsize, int frame_number, qlonglong scanId, bool second_angle)
{
    if (m_bStopped)
        return;
    m_nProcessedDataLength = nsize;

    bool bBufferAvailable = false;
    if (m_bufferProcessed.size() < PROCESSED_BUFFER_SIZE)
    {
        float* buffer = new float[nsize];
        if (!buffer)
        {
            qDebug() << "can't allocate ";
        }
        else
        {
            memcpy(buffer, ptr, nsize*sizeof(float));
            QMutexLocker ml(&m_mutex);
            m_bufferProcessed << buffer;
            bBufferAvailable = true;
            emit ProcessedDataReady(buffer, nsize, frame_number, scanId, second_angle);
        }
    }

    if (!bBufferAvailable)
    {
//        qDebug() << "Buffer full" << m_nSourceFrame << frame_number;
        QMutexLocker ml(&m_mutex);
        float* oldest = m_bufferProcessed[0];
        m_bufferProcessed.removeAt(0);
        memcpy(oldest, ptr, nsize*sizeof(float));
        m_bufferProcessed << oldest;
        emit ProcessedDataReady(oldest, nsize, frame_number, scanId, second_angle);
    }

    if (m_nProcessedFrame < frame_number)
    {
        m_nProcessedFrame = frame_number;
        emit DisplayDataReady(m_bufferProcessed.last(), nsize, frame_number);

        if (!m_bStopped && (Global::ptr()->GetScanMode() == Global::Mode1D || Global::ptr()->GetScanMode() == Global::Mode2D))
        {
            if (m_bufferSource.size() > m_nSourceFrame-m_nProcessedFrame)
            {
                int dataLength = (m_nSizeZ/2)*(m_bDualSource?3:1);
                int nOffset = nsize/dataLength-1;
                int nSourceIndex = m_bufferSource.size()-(m_nSourceFrame-m_nProcessedFrame)-1;
                if (nSourceIndex >= 0)
                    emit OneDDataReady(m_bufferSource[nSourceIndex]+nOffset*dataLength,
                        m_bufferProcessed.last()+nOffset*dataLength, dataLength, frame_number);
            }
        }
    }
}

/*
void DataStreamHandler::OnFrameProcessed(const float* ptr, int nsize, int frame_number, qlonglong scanId)
{
    QMutexLocker ml(&m_mutex);

    if (m_bStopped)
        return;
    m_nProcessedDataLength = nsize;
    float* buffer = NULL;
    if (frame_number <= m_nProcessedFrame)
    {
        int n = m_bufferProcessed.size()-(m_nProcessedFrame-frame_number)-1;
        if (m_bufferProcessed[n] == NULL)
            m_bufferProcessed[n] = new float[nsize];
        buffer = m_bufferProcessed[n];
        if (!buffer)
            qDebug() << "Cannot allocate buffer";
    }

    if (buffer == NULL)
    {
        for (int i = 0; i < frame_number-m_nProcessedFrame-1; i++)
            m_bufferProcessed << NULL;
        buffer = new float[nsize];
        if (buffer)
        {
            m_bufferProcessed << buffer;
            m_nProcessedFrame = frame_number;
        }
        else
            qDebug() << "Cannot allocate buffer";
    }
    if (buffer)
    {
        memcpy(buffer, ptr, nsize*sizeof(float));
    }

    while (m_bufferProcessed.size() > PROCESSED_BUFFER_SIZE)
    {
        delete[] m_bufferProcessed.at(0);
        m_bufferProcessed.removeAt(0);
    }

//    qDebug() << "frame: " << m_nSourceFrame << frame_number ;
    if (m_nProcessedFrame == frame_number)
    {
        emit DisplayDataReady(m_bufferProcessed.last(), nsize, frame_number);

        if (!m_bStopped && (Global::ptr()->GetScanMode() == Global::Mode1D || Global::ptr()->GetScanMode() == Global::Mode2D))
        {
            if (m_bufferSource.size() > m_nSourceFrame-m_nProcessedFrame)
            {
                int dataLength = (m_nSizeZ/2)*(m_bDualSource?3:1);
                int nOffset = nsize/dataLength-1;
                emit OneDDataReady(m_bufferSource[m_bufferSource.size()-1-(m_nSourceFrame-m_nProcessedFrame)]+nOffset*dataLength,
                    m_bufferProcessed.last()+nOffset*dataLength, dataLength, frame_number);
            }
        }
    }
    if (buffer)
    {
        emit ProcessedDataReady(buffer, nsize, frame_number, scanId);
    }
}
*/

void DataStreamHandler::ReadNewestProcessedData(char *buffer_out)
{
    if (!m_bufferProcessed.isEmpty() && m_bufferProcessed.last())
    {
        memcpy(buffer_out, (char*)m_bufferProcessed.last(), sizeof(float)*m_nProcessedDataLength);
    }
}
