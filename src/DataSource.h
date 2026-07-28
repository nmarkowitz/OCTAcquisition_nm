#ifndef DATASOURCE_H
#define DATASOURCE_H

#include <QObject>
#include <QTimer>
#include <QFile>
#include <QMutex>
#include <QVariantMap>
#include <QDebug>

#ifndef NUM_SECONDARY_BUFFERS
#define NUM_SECONDARY_BUFFERS  512
#endif

class QTimer;
class QFile;

class DataSource : public QObject
{
    Q_OBJECT
public:
    explicit DataSource(const QString& name, QObject *parent = 0);
    ~DataSource();

    QVariantMap GetZInfo()
    {
        QVariantMap map;
        map["Size"] = m_nZSize;
        map["Fov"] = m_dZFov;
        return map;
    }

    virtual bool HasDualSource()
    {
        return false;
    }

    bool IsDualSourceOn()
    {
        return HasDualSource() && m_bActiveSource[0] && m_bActiveSource[1];
    }

    bool IsSourceOn(int n)
    {
        return m_bActiveSource[n];
    }

    bool IsFullSpeed()
    {
        return m_bFullSpeedMode;
    }

    bool IsScanY()
    {
        return m_bScanY;
    }

    int GetALineExtra()
    {
        return m_nALineExtra;
    }

    int GetBLineExtra()
    {
        return m_nBLineExtra;
    }

    QString GetName()
    {
        return m_sName;
    }

    bool GetExternalTrigger()
    {
        return m_bExternalTrigger;
    }

    bool GetOutputCombinedOnly()
    {
        return m_bOutputCombinedOnly;
    }

    bool GetErrorOccurred()
    {
        return m_bErrorOccurred;
    }

signals:
//    void DataAvailable(const qint16* data, int nsize, int frame_number);
    void DataAvailable(const qint16* data, int nsize, int frame_number, qlonglong scan_id = 0);
    void Started();
    void Stopped();
    void Error(const QString& msg, int level = -1);

public slots:
    qlonglong Scan(int nScanMode);
    void Stop();

    virtual bool SetScanInfo(const QVariantMap& info);
    void SetProcessMode(int n)
    {
        m_nProcessMode = n;
    }

    void SetSource0(bool bActive)
    {
        m_bActiveSource[0] = bActive;
    }

    void SetSource1(bool bActive)
    {
        m_bActiveSource[1] = bActive;
    }

    void SetScanY(bool b)
    {
        m_bScanY = b;
    }

    void SetExternalTrigger(bool bExternal)
    {
        m_bExternalTrigger = bExternal;
    }

    void SetExternalTriggerEnabled(bool enabled)
    {
        m_bExternalTriggerEnabled = enabled;
    }

    void SetOutputCombinedOnly(bool bOnly)
    {
        m_bOutputCombinedOnly = bOnly;
    }

    void SetRecording(bool b)
    {
        m_bRecording = b;
    }

    void SetIgnoreOverwrite(bool b)
    {
        m_bIgnoreOverwrite = b;
    }

    virtual void PostRecordingCleanUp() {};

protected slots:
    void Run();

protected:
    virtual void DoStartUp() = 0;
    virtual void DoStop() = 0;
    virtual void DoRun() = 0;
    virtual void ReallocateBuffers();
    virtual void ReleaseDataBuffers();

    QString m_sName;

    bool    m_bToStop;
    int     m_nScanMode;

    // data size in points
    int     m_nDataSize;
    int     m_nXSize;
    int     m_nYSize;
    int     m_nZSize;
    double  m_dZFov;
    bool    m_bActiveSource[2];

    int     m_nProcessMode;
    QMutex  m_mutex;
    bool    m_bFullSpeedMode;
    bool    m_bScanY;
    int     m_nAScanRepeats;
    int     m_nBScanRepeats;
    int     m_nALineFrequency;
    int     m_nALineExtra;
    int     m_nBLineExtra;
    short int** m_bufferList;
    unsigned short int* m_bufferUnsigned;
    int     m_nTargetFrame;

    bool    m_bExternalTrigger;
    bool    m_bExternalTriggerEnabled;
    bool    m_bOutputCombinedOnly;

    bool    m_bRecording;
    bool    m_bErrorOccurred;

    bool    m_bIgnoreOverwrite;

    qlonglong   m_nScanId;
};

#endif // DATASOURCE_H
