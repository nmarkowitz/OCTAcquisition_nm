#include "DataProcessors.h"
#include <QThread>
#include <QDebug>
#include "Global.h"
#include "DataProcessor.h"
#include <QMutexLocker>

DataProcessors::DataProcessors(QObject *parent) : QObject(parent),
    m_bSingleFrameDataReady(false), m_nDataSize(0)
{
    InitializeAll();
}

DataProcessors::~DataProcessors()
{
    ClearAll();
}

QVariantMap DataProcessors::GetReconstructionState()
{
    QVariantMap state;
    if (m_processors.isEmpty())
        return state;

    // The numerical worker owns its arrays in a separate thread; a blocking queued call takes a
    // consistent snapshot without racing an active reference update.
    QMetaObject::invokeMethod(m_processors[0],
                              "GetReconstructionState",
                              Qt::BlockingQueuedConnection,
                              Q_RETURN_ARG(QVariantMap, state));
    return state;
}

void DataProcessors::InitializeAll()
{
    ClearAll();
    for (int i = 0; i < NUM_OF_PROCESSORS; i++)
    {
        DataProcessor* p = new DataProcessor;
        connect(p, SIGNAL(DataAvailable(const float*,int,int,qlonglong)),
                this, SLOT(OnProcessedDataAvailable(const float*,int,int,qlonglong)));
        connect(p, SIGNAL(PhaseDataAvailable(float*,int,int)),
                SIGNAL(PhaseDataAvailable(float*,int,int)));

        QThread* th = new QThread;
        p->moveToThread(th);
        th->start();
        th->setPriority(QThread::HighPriority);
        m_threads << th;
        m_processors << p;
        m_idleProcessors << p;
    }
    connect(m_processors[0], SIGNAL(ReferenceReady()), SLOT(OnReferenceReady()));
    connect(m_processors[0], SIGNAL(FocusDataAvailable(float*,int)), SIGNAL(FocusDataAvailable(float*,int)));
    connect(m_processors[0], SIGNAL(DepthInfoAvailable(double,double)), SIGNAL(DepthInfoAvailable(double,double)));
    connect(m_processors[0], SIGNAL(FocusDataAvailable(float*, int)), SLOT(SetSingleFrameDataFlag()));
    connect(m_processors[0], SIGNAL(DepthInfoAvailable(double,double)), SLOT(SetSingleFrameDataFlag()));
    connect(m_processors[0], SIGNAL(SurfaceDataAvailable(float*,int,int,int)), SIGNAL(SurfaceDataAvailable(float*,int,int,int)));
}


void DataProcessors::ClearAll()
{
    for (int i = 0; i < m_processors.size(); i++)
    {
        m_threads[i]->quit();
        m_threads[i]->wait();
        m_threads[i]->deleteLater();
        m_processors[i]->deleteLater();
    }
    m_threads.clear();
    m_processors.clear();
    m_idleProcessors.clear();
    for (int i = 0; i < m_buffers.size(); i++)
        delete[] m_buffers[i];
    m_buffers.clear();
}

void DataProcessors::OnSourceDataAvailable(const qint16 *data, int nSize, int nFrame, qlonglong nScanId)
{
    QMutexLocker ml(&m_mutex);
    if (m_nProcessMode != DataProcessor::PM_Scan)
    {
        if (!m_bSingleFrameDataReady)
        {
            m_processors[0]->ReceiveData(data, nSize, nFrame, nScanId);
            m_bSingleFrameDataReady = true;
        }
    }
    else
    {
        if (m_idleProcessors.isEmpty())
        {
            qDebug() << "overloaded";
        }
        else
        {
            DataProcessor* p = m_idleProcessors[0];
            m_idleProcessors.removeAt(0);
            p->ReceiveData(data, nSize, nFrame, nScanId);
        }
    }
}

void DataProcessors::OnProcessedDataAvailable(const float *buffer, int nSize, int nFrame, qlonglong nScanId)
{
    static qlonglong nIndex = 0;
    DataProcessor* p = qobject_cast<DataProcessor*>(sender());
    if (p)
    {
        if (nSize != m_nDataSize)
        {
            m_nDataSize = nSize;
            for (int i = 0; i < m_buffers.size(); i++)
                delete[] m_buffers[i];
            m_buffers.clear();
            for (int i = 0; i < 512; i++)
            {
                float* f = new float[nSize];
                m_buffers << f;
            }
        }
        float* local_buffer = m_buffers[(nIndex++)%m_buffers.size()];
        memcpy(local_buffer, buffer, sizeof(float)*nSize);
        emit ProcessedDataAvailable(local_buffer, nSize, nFrame, nScanId, property("SecondAngle").toBool());
        QMutexLocker ml(&m_mutex);
        if (!m_idleProcessors.contains(p))
            m_idleProcessors << p;
    //    qDebug() << "idle count" << m_idleProcessors.count();
    }
}


void DataProcessors::SetMode(int mode)
{
    m_nProcessMode = mode;
    if (mode != DataProcessor::PM_Scan)
    {
        m_processors[0]->SetMode(mode);
        m_bSingleFrameDataReady = false;
    }
    else
    {
        m_idleProcessors = m_processors;
        for (int i = 0; i < m_processors.size(); i++)
        {
            m_processors[i]->SetMode(mode);
        }
    }
}

void DataProcessors::OnReferenceReady()
{
    for (int i = 1; i < m_processors.size(); i++)
        m_processors[i]->CopyReference(m_processors[0]);
    m_bSingleFrameDataReady = true;
    emit ReferenceReady();
}

void DataProcessors::SetDispersionCoefficient(float value)
{
    //    for (int i = 0; i < m_processors.size(); i++)
    //    {
    //        m_processors[i]->SetDispersionCoefficient(value);
    //    }
}

void DataProcessors::SetDataInfo(const QVariantMap& info_in)
{
    QVariantMap info = info_in;
    if (info.contains("ProcessMode"))
        SetMode(info["ProcessMode"].toInt());

    setProperty("SecondAngle", info_in.value("SecondAngle"));

    for (int i = 0; i < m_processors.size(); i++)
    {
        m_processors[i]->SetDataInfo(info);
    }
    int nObjective = info["Objective"].toInt();
    QVariantMap map = Global::mObjectives[nObjective].toMap();
    m_processors[0]->ReadDispComp(Global::mConfigPath + map["dispersion_compensation"].toString());
    for (int i = 1; i < m_processors.size(); i++)
        m_processors[i]->CopyDispComp(m_processors[0]);
}

void DataProcessors::SetSpectralShaping(bool val, int method)
{
    for (int i = 0; i < m_processors.size(); i++)
    {
        m_processors[i]->SetSpectralShaping(val, method);
    }
}

void DataProcessors::SetAlineJitterCorrection(bool val)
{
    for (int i = 0; i < m_processors.size(); i++)
    {
        m_processors[i]->SetAlineJitterCorrection(val);
    }
}

