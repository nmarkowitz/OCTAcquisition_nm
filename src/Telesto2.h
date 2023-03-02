#ifndef Telesto2_H
#define Telesto2_H

#include "DataSource.h"
#include "niimaq.h"

class Telesto2 : public DataSource
{
    Q_OBJECT
public:
    explicit Telesto2(QObject *parent = 0);

    QString GetErrorMessage();

    bool IsActive();

    bool HasDualSource()
    {
        return false;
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

#endif // Telesto2_H
