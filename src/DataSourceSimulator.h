#ifndef DATASOURCESIMULATOR_H
#define DATASOURCESIMULATOR_H

#include "DataSource.h"
#include <QTimer>
#include <QFile>

class QTimer;
class QFile;

class DataSourceSimulator : public DataSource
{
    Q_OBJECT
public:
    explicit DataSourceSimulator(QObject *parent = 0);
    ~DataSourceSimulator();

    bool IsActive() { return m_bActive; }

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
    bool ReadData(char* buffer, int nsize);

    QFile   m_file;
    QFile   m_fileReference;
    int     m_nFrameNumber;
    bool    m_bActive;
    float*  m_bufferRaw;
    qint16* m_bufferOut;
};

#endif // DATASOURCESIMULATOR_H
