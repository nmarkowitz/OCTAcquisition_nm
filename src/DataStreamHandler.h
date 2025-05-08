#ifndef DATASTREAMHANDLER_H
#define DATASTREAMHANDLER_H

#include <QObject>
#include <QList>
#include <QThread>
#include <QMutex>

class DataStreamHandler : public QObject
{
    Q_OBJECT
public:
    explicit DataStreamHandler(QObject *parent = 0);
    ~DataStreamHandler();

    void ReadNewestProcessedData(char* buffer_out);

    int GetCurrentSourceFrame()
    {
        return m_nSourceFrame;
    }

signals:
    void ProcessingRequested(const qint16* ptr, int nsize, int frame_number, qlonglong scanId);
    void ProcessedDataReady(const float* buffer, int nsize, int frame_number, qlonglong scanId, bool second_angle);
    void DisplayDataReady(const float* buffer, int nsize, int frame_number);
    void OneDDataReady(const qint16* rawdata, const float* data, int nSize, int frame_number);
    void SourceDataBufferReady(const qint16* ptr, int nsize, int frame_number, qlonglong scanId);
    void MaxFrameReached();

public slots:
    void OnSourceDataAvailable(const qint16* ptr, int nsize, int frame_number, qlonglong scanId);
    void OnFrameProcessed(const float* ptr, int nsize, int frame_number, qlonglong scanId, bool second_angle);
    void ReleaseAllBuffers();
    void SetDataInfo(const QVariantMap& info);
    void Reset();
    void Stop();
    void Start();
    void SetSizeZ(int n)
    {
        m_nSizeZ = n;
    }

private:
    int   m_nSourceFrame;
    int   m_nProcessedFrame;
    int   m_nFrameTarget;

    QList<qint16*>  m_bufferSource;
    QList<float*>   m_bufferProcessed;
    int   m_nSizeZ;
    int   m_nDataLength;        // data length in points (pixels or whatever)
    int   m_nProcessedDataLength;   // in points
    QThread         m_threadProcess;
    bool  m_bAllProcessed;
    bool  m_bStopped;
    bool  m_bRawSavingMode;
    bool  m_bDualSource;
    int   m_nMaxFrame;

    QMutex m_mutex;
};

#endif // DATASTREAMHANDLER_H
