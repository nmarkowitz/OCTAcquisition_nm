#ifndef DualCamera_H
#define DualCamera_H

#include "DataSource.h"
#include "niimaq.h"

class DualCamera : public DataSource
{
    Q_OBJECT
public:
    explicit DualCamera(QObject *parent = 0);
    ~DualCamera();

    QString GetErrorMessage();

    bool IsActive();

    bool HasDualSource()
    {
        return true;
    }

signals:

public slots:
    bool SetScanInfo(const QVariantMap& info);
    void TurnOnSLD(bool bOn);

protected:
    void DoStartUp();
    void DoStop();
    void DoRun();
    void ReallocateBuffers();
    void ReleaseDataBuffers();

private:
    INTERFACE_ID   m_nInterfaceId;
    SESSION_ID     m_nSessionId;
    int     m_nErrorCode;
    short int*  m_buffer;
    int         m_bufAddrSize;
    bool        m_bPhaseCorrection;
};

#endif // DualCamera_H
