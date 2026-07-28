#include "DataSource.h"
#include <QMutexLocker>
#include "Global.h"
#include <QDebug>
#include <QDateTime>

DataSource::DataSource(const QString& name, QObject *parent) : QObject(parent),
    m_sName(name),
    m_nScanMode(0),
    m_nXSize(512),
    m_nZSize(1024),
    m_nYSize(1),
    m_dZFov(1.1),
    m_nDataSize(m_nXSize*m_nZSize),
    m_bToStop(false),
    m_bFullSpeedMode(false),
    m_bScanY(false),
    m_nAScanRepeats(1),
    m_nBScanRepeats(1),
    m_nALineFrequency(1),
    m_nALineExtra(20),
    m_nBLineExtra(20),
    m_bufferList(NULL),
    m_nTargetFrame(0),
    m_bExternalTrigger(false),
    m_bExternalTriggerEnabled(true),
    m_nScanId(0),
    m_bRecording(false),
    m_bOutputCombinedOnly(false),
    m_bufferUnsigned(NULL)
{
    m_bActiveSource[0] = true;
    m_bActiveSource[1] = false;
    connect(this, SIGNAL(Started()), SLOT(Run()));
}

DataSource::~DataSource()
{
    Stop();
    ReleaseDataBuffers();
}

void DataSource::ReleaseDataBuffers()
{
    if (m_bufferList)
    {
        for (int i = 0; i < NUM_SECONDARY_BUFFERS; i++)
        {
            delete[] m_bufferList[i];
        }
        delete[] m_bufferList;
        m_bufferList = NULL;
    }
    if (m_bufferUnsigned)
    {
        delete[] m_bufferUnsigned;
        m_bufferUnsigned = NULL;
    }
}

qlonglong DataSource::Scan(int nScanMode)
{
    m_nScanId = QDateTime::currentMSecsSinceEpoch();
    m_nScanMode = nScanMode;
    DoStartUp();
    emit Started();
    return m_nScanId;
}

void DataSource::Stop()
{
    QMutexLocker locker(&m_mutex);
    m_bToStop = true;
}

void DataSource::Run()
{
    m_bToStop = false;
    m_bErrorOccurred = false;
    DoRun();
    DoStop();
    emit Stopped();
}

bool DataSource::SetScanInfo(const QVariantMap &info)
{
    if (info.contains("ProcessMode"))
        SetProcessMode(info["ProcessMode"].toInt());

    m_nXSize = info["SizeX"].toInt();
    m_nYSize = info["SizeY"].toInt();
//    m_nZSize = info["SizeZ"].toInt();
    m_nScanMode = Global::ptr()->GetScanMode();
    m_bFullSpeedMode = info["FullSpeed"].toBool();

    m_nALineExtra = info["ALineExtra"].toInt();
    m_nBLineExtra = info["BLineExtra"].toInt();
    m_nAScanRepeats = info["AScanAveraging"].toInt();
    m_nBScanRepeats = info["BScanAveraging"].toInt();
    m_nALineFrequency = (int)(info["Speed"].toDouble()*1000);
    if (m_nScanMode == Global::Mode3D && info["Recording"].toBool())
    {
        m_nTargetFrame = m_nYSize*m_nBScanRepeats;
        if (m_nAScanRepeats > 1)
            m_nTargetFrame = m_nYSize*m_nXSize;
    }
    else
        m_nTargetFrame = 0;

    if (m_nScanMode == Global::Mode1D)
        m_nAScanRepeats = 1;

//    if (m_nAScanRepeats > 1)
//        m_nXSize *= m_nAScanRepeats;

//    if (m_nBScanRepeats > 1)
//        m_nXSize *= m_nBScanRepeats;

    // m_nDataSize is not used for real source
    switch (m_nScanMode)
    {
    case Global::Mode1D:
        m_nDataSize = m_nZSize;
        break;
    case Global::Mode2D:
        break;
    case Global::Mode3D:
    case Global::Calibration:
        m_nDataSize = m_nZSize*m_nXSize;
        break;
    case Global::PhaseCorrection:
        m_nDataSize = m_nZSize*m_nXSize;
        break;
    }

    return true;
}

void DataSource::ReallocateBuffers()
{
    ReleaseDataBuffers();

    m_bufferList = new short*[NUM_SECONDARY_BUFFERS];
    for (int i = 0; i < NUM_SECONDARY_BUFFERS; i++)
    {
        m_bufferList[i] = new short[m_nZSize*m_nXSize*(IsDualSourceOn()?2:1)];
    }
    m_bufferUnsigned = new unsigned short[m_nZSize*m_nXSize*(IsDualSourceOn()?2:1)];
}
