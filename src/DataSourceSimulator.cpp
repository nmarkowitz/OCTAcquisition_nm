#include "DataSourceSimulator.h"
#include <QDebug>
#include <QThread>
#include "DataProcessor.h"
#include <Global.h>
#include "NiftiWriter.h"

#define SEEK_OFFSET sizeof(NiftiHeader)

DataSourceSimulator::DataSourceSimulator(QObject *parent) :
    DataSource("Simulator", parent), m_bActive(false), m_bufferOut(NULL)
{
    m_nZSize = 2048;
//    m_file.setFileName("E:/test_data/test_spectral_001.nii");
    m_file.setFileName("E:/data/081115/test_spectral_004.nii");
    m_fileReference.setFileName("E:/test_data/test_spectral_002.nii");
}

DataSourceSimulator::~DataSourceSimulator()
{
}

void DataSourceSimulator::DoStartUp()
{
    m_bActive = true;
    ReallocateBuffers();

    m_nFrameNumber = 0;
    if (m_file.open(QIODevice::ReadOnly) && m_fileReference.open(QIODevice::ReadOnly))
    {
        m_file.seek(SEEK_OFFSET);
        m_fileReference.seek(SEEK_OFFSET);
    }
    else
    {
        qDebug() << "Can not open simulated data file";
    }
    qDebug() << "started";
}

void DataSourceSimulator::DoStop()
{
    m_file.close();
    m_fileReference.close();
}

void DataSourceSimulator::DoRun()
{
    while (!m_bToStop)
    {
        if (ReadData((char*)m_bufferOut, m_nDataSize*sizeof(qint16)))
        {
//            for (int i = 0; i < m_nDataSize; i++)
//                m_bufferOut[i] = (qint16)m_bufferRaw[i];
            emit DataAvailable(m_bufferOut, m_nDataSize, m_nFrameNumber++);
            QThread::msleep(20);
        }
    }
    m_bActive = false;
}

void DataSourceSimulator::ReallocateBuffers()
{
    // must call parent first
    DataSource::ReallocateBuffers();

    m_bufferOut = new qint16[m_nDataSize];
}

void DataSourceSimulator::ReleaseDataBuffers()
{
    DataSource::ReleaseDataBuffers();
    if (m_bufferOut)
    {
        delete[] m_bufferOut;
        m_bufferOut = NULL;
    }
}

bool DataSourceSimulator::ReadData(char *buffer, int nsize)
{
    QFile& file = (m_nProcessMode == DataProcessor::PM_Reference? m_fileReference:m_file);
    if (file.atEnd())
    {
        file.seek(SEEK_OFFSET);
     //   qDebug() << "end of file. rewinding.";
    }
    bool bSuccess = (file.read(buffer, nsize) == nsize);
    if (m_nScanMode != Global::Mode1D && m_nScanMode != Global::PhaseCorrection)
        file.seek(file.pos()+2048*512*sizeof(qint16)-nsize);
    return bSuccess;
}
