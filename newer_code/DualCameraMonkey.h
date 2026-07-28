#ifndef DualCameraMonkey_H
#define DualCameraMonkey_H

#include "DataSource.h"
#include "niimaq.h"
#include <QObject>
#include <NIDAQmx.h>

namespace DAQConstants {
constexpr double kTimebaseHz   = 100e6; // 100 MHz
constexpr double kInvTimebase  = 1.0 / kTimebaseHz;
}
class SaperaAcquisition;
struct TimeStampWriter;
class DualCameraMonkey : public DataSource
{
    Q_OBJECT
public:
    explicit DualCameraMonkey(QObject *parent = 0);
    ~DualCameraMonkey() override = default;

    QString GetErrorMessage();

    bool HasDualSource() override
    {
        return true;
    }

    void setSaperaCameras(SaperaAcquisition* cam0, SaperaAcquisition* cam1){
        m_cam0 = cam0;
        m_cam1 = cam1;
    }

signals:

public slots:
    bool SetScanInfo(const QVariantMap& info) override;
    void PostRecordingCleanUp() override
    {
        DisposeCameraBuffer();
    }

protected:
    void DoStartUp() override;
    void DoStop() override;
    void DoRun() override;
    void ReallocateBuffers() override;
    void ReleaseDataBuffers() override;
    void DisposeCameraBuffer();

private:
    INTERFACE_ID   m_nInterfaceId;
    SESSION_ID     m_nSessionId;
    int     m_nErrorCode = 0;
    short int*  m_buffer = nullptr;
    bool        m_bPhaseCorrection = false;

    double m_invHz = DAQConstants::kInvTimebase;
    quint32 m_tick0 = 0;
    bool   m_haveT0 = false;
    static int32 CVICALLBACK OnTTLBatchCh1(TaskHandle task, int32 type, uInt32 nSamples, void* cbData);
    static int32 CVICALLBACK OnTTLBatchCh2(TaskHandle task, int32 type, uInt32 nSamples, void* cbData);
    static int32 CVICALLBACK OnTTLBatchCh3(TaskHandle task, int32 type, uInt32 nSamples, void* cbData);
    std::unique_ptr<TimeStampWriter> m_ttlWriterCh1;
    std::unique_ptr<TimeStampWriter> m_ttlWriterCh2;
    std::unique_ptr<TimeStampWriter> m_ttlWriterCh3;
    QString m_ttlLogPath;

    SaperaAcquisition* m_cam0 = nullptr;
    SaperaAcquisition* m_cam1 = nullptr;

    struct PreviousSetting {
        int x_size = 0;
        int z_size = 0;
        int aline_total = 0;
        int bline_total = 0;
        bool active_source0 = false;
        bool active_source1 = false;
        bool external_mode = false;
        int frames_per_burst = 0;
    } m_prevOpt;

};

#endif // DualCameraMonkey_H
