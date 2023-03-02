#ifndef DataSourceSimulatorDual_H
#define DataSourceSimulatorDual_H

#include "DataSource.h"
#include <QTimer>
#include <QFile>

class QTimer;
class QFile;

class DataSourceSimulatorDual : public DataSource
{
    Q_OBJECT
public:
    explicit DataSourceSimulatorDual(QObject *parent = 0);
    ~DataSourceSimulatorDual();

    bool IsActive() { return m_bActive; }

    bool HasDualSource()
    {
        return true;
    }

signals:

public slots:

protected slots:

protected:
    virtual void DoStartUp();
    virtual void DoStop();
    virtual void DoRun();
    virtual void ReallocateBuffers();
    virtual void ReleaseDataBuffers();

private:
    bool ReadData();

    QFile   m_file, m_file2;
    QFile   m_fileReference, m_fileReference2;
    int     m_nFrameNumber;
    bool    m_bActive;
    qint16* m_bufferOut;
};

#endif // DataSourceSimulatorDual_H
