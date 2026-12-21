#ifndef DATAPROCESSORS_H
#define DATAPROCESSORS_H

#include <QObject>
#include <QList>
#include <QThread>
#include <QVariantMap>
#include <QMutex>
#include <QAtomicInt>

#define NUM_OF_PROCESSORS   256

class DataProcessor;
class QThread;

class DataProcessors : public QObject
{
    Q_OBJECT
public:
    explicit DataProcessors(QObject *parent = 0);
    ~DataProcessors();

    void InitializeAll();
    /// Frames dropped because every processor was busy, since the last call; resets the count.
    /// Thread-safe.
    int TakeDroppedFrameCount()
    {
        return m_nDroppedFrames.fetchAndStoreOrdered(0);
    }

signals:
    void ProcessedDataAvailable(const float* buffer, int nSize, int nFrame, qlonglong scan_id, bool second_angle);
    void ReferenceReady();
    void FocusDataAvailable(float* data, int nsize);
    void SurfaceDataAvailable(float* data, int size, int start, int end);
    void DepthInfoAvailable(double, double);
    void PhaseDataAvailable(float* data, int nsize, int frame);

public slots:
    /// Obtains a thread-safe reconstruction snapshot from the primary numerical worker.
    /// @return Reference-dependent arrays shared by all processing workers.
    QVariantMap GetReconstructionState();
    void ClearAll();
    void OnSourceDataAvailable(const qint16 *data, int nSize, int nFrame, qlonglong scan_id);
    void OnProcessedDataAvailable(const float* buffer, int nSize, int nFrame, qlonglong scan_id);
    void SetMode(int mode);
    void SetDispersionCoefficient(float value);
    void SetDataInfo(const QVariantMap& info);
    void OnReferenceReady();
    void SetSpectralShaping(bool val, int method);
    void SetSingleFrameDataFlag()
    {
        m_bSingleFrameDataReady = true;
    }

protected:
    QList<DataProcessor*>   m_processors;
    QList<DataProcessor*>   m_idleProcessors;
    QList<QThread*>         m_threads;
    int                     m_nProcessMode;
    bool                    m_bSingleFrameDataReady;
    QMutex                  m_mutex;
    QList<float*>           m_buffers;
    int                     m_nDataSize;
    QAtomicInt              m_nDroppedFrames; // Frames dropped while overloaded.
};


#endif // DATAPROCESSORS_H
