#ifndef SweptSourceDigitizer_H
#define SweptSourceDigitizer_H

#include "DataSource.h"
#include <NIDAQmx.h>
#include <QElapsedTimer>
#include <QMutex>
#include <memory>
#include <vector>

struct TimeStampWriter;

class SweptSourceDigitizer : public DataSource
{
    Q_OBJECT
public:
    explicit SweptSourceDigitizer(QObject *parent = 0);
    ~SweptSourceDigitizer();

    QString GetErrorMessage();

    bool HasDualSource()
    {
        return true;
    }

signals:

public slots:
    bool SetScanInfo(const QVariantMap& info);
    void TurnOnSLD(bool bOn);
    void CompleteExternalVolume();
    void CancelExternalVolume();
    void PostRecordingCleanUp()
    {
        DisposeCameraBuffer();
    }

protected:
    void DoStartUp();
    void DoStop();
    void DoRun();
    void ReallocateBuffers();
    void ReleaseDataBuffers();
    void DisposeCameraBuffer();
    void InitBoardHandle();

private:
    static int32 CVICALLBACK OnTTLBatchCh1(TaskHandle task, int32 type, uInt32 nSamples, void* callbackData);
    static int32 CVICALLBACK OnTTLBatchCh2(TaskHandle task, int32 type, uInt32 nSamples, void* callbackData);
    void RecordTimestampSamples(const std::vector<uInt32>& ticks, bool channelOne);
    bool WaitForMovementRequestLevel(
        uInt8 expectedLevel,
        int timeoutMs,
        const QString& description,
        QString& errorMessage);

    int     m_nErrorCode;
    short int*  m_buffer;
    int         m_bufAddrSize;
    bool        m_bPhaseCorrection;

    double m_invHz;
    quint32 m_tick0;
    bool m_haveT0;
    bool m_ttlConfigured;
    bool m_externalVolumeCompleted;
    bool m_cancelExternalResetWait;
    QElapsedTimer m_responseHighTimer;
    QMutex m_ttlMutex;
    std::vector<uInt32> m_pendingTicksCh2;
    std::unique_ptr<TimeStampWriter> m_ttlWriterCh1;
    std::unique_ptr<TimeStampWriter> m_ttlWriterCh2;
    QString m_ttlLogPath;

    struct PreviousSetting {
        int x_size;
        int z_size;
        int aline_total;
        int bline_total;
        bool active_source0;
        bool active_source1;
    };

    PreviousSetting  m_prevOpt;
};

#endif // SweptSourceDigitizer_H
