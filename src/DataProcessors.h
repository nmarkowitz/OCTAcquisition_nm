#ifndef DATAPROCESSORS_H
#define DATAPROCESSORS_H

#include <QObject>
#include <QList>
#include <QThread>
#include <QVariantMap>
#include <QMutex>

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
    void SetAlineJitterCorrection(bool val);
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
};


#endif // DATAPROCESSORS_H
