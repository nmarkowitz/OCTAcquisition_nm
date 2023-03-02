#ifndef ImaqConnector2_H
#define ImaqConnector2_H

#include "DataSource.h"
#include "niimaq.h"

class ImaqConnector2 : public DataSource
{
    Q_OBJECT
public:
    explicit ImaqConnector2(QObject *parent = 0);

    QString GetErrorMessage();

    bool IsActive();

signals:

public slots:
    bool SetScanInfo(const QVariantMap& info);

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
};

#endif // ImaqConnector2_H
