#include "DataSourceSimulatorDual.h"
#include <QDebug>
#include <QThread>
#include "DataProcessor.h"

#define SEEK_OFFSET 0

DataSourceSimulatorDual::DataSourceSimulatorDual(QObject *parent) :
    DataSource("Dual Camera Simulator", parent), m_bActive(false), m_bufferOut(NULL)
{
    m_bActiveSource[1] = true;
    m_nZSize = 2048;
    if (1)
    {
        m_file.setFileName("e:\\Acquisition_code\\Acquisition_loop_2camera_triggered\\052015\\2DichroicQwp850M_0.dat");
        m_file2.setFileName("e:\\Acquisition_code\\Acquisition_loop_2camera_triggered\\052015\\2DichroicQwp850C_0.dat");
        m_fileReference.setFileName("e:\\Acquisition_code\\Acquisition_loop_2camera_triggered\\051915\\Ref2DichroicQwp22p5M.dat");
        m_fileReference2.setFileName("e:\\Acquisition_code\\Acquisition_loop_2camera_triggered\\051915\\Ref2DichroicQwp22p5C.dat");
    }
    else
    {
        m_file.setFileName("E:/src/SimulatorData2/2DichroicQwp850_1.dat");
        m_file2.setFileName("E:/src/SimulatorData2/2DichroicQwp850_2.dat");
        m_fileReference.setFileName("E:/src/SimulatorData2/Ref2DichroicQwp22p5_1.dat");
        m_fileReference2.setFileName("E:/src/SimulatorData2/Ref2DichroicQwp22p5_2.dat");
    }
}

DataSourceSimulatorDual::~DataSourceSimulatorDual()
{
}

void DataSourceSimulatorDual::DoStartUp()
{
    m_bActive = true;
    ReallocateBuffers();

    m_nFrameNumber = 0;
    if (m_file.open(QIODevice::ReadOnly) && m_fileReference.open(QIODevice::ReadOnly) &&
            m_file2.open(QIODevice::ReadOnly) && m_fileReference2.open(QIODevice::ReadOnly))
    {
        m_file.seek(SEEK_OFFSET);
        m_fileReference.seek(SEEK_OFFSET);
        m_file2.seek(SEEK_OFFSET);
        m_fileReference2.seek(SEEK_OFFSET);
    }
    else
    {
        qDebug() << "Can not open simulated data file";
    }
    qDebug() << "started";
}

void DataSourceSimulatorDual::DoStop()
{
    m_file.close();
    m_fileReference.close();
    m_file2.close();
    m_fileReference2.close();
}

void DataSourceSimulatorDual::DoRun()
{
    while (!m_bToStop)
    {
        if (ReadData())
        {
            if (m_bActiveSource[0] && m_bActiveSource[1])
                emit DataAvailable(m_bufferOut, m_nDataSize*2, m_nFrameNumber++);
            else if (m_bActiveSource[0])
                emit DataAvailable(m_bufferOut, m_nDataSize, m_nFrameNumber++);
            else
                emit DataAvailable(m_bufferOut+m_nDataSize, m_nDataSize, m_nFrameNumber++);
            QThread::msleep(20);

        }
    }
    m_bActive = false;
}

void DataSourceSimulatorDual::ReallocateBuffers()
{
    // must call parent first
    DataSource::ReallocateBuffers();

    m_bufferOut = new qint16[m_nDataSize*2];
}

void DataSourceSimulatorDual::ReleaseDataBuffers()
{
    DataSource::ReleaseDataBuffers();

    if (m_bufferOut)
    {
        delete[] m_bufferOut;
        m_bufferOut = NULL;
    }
}

bool DataSourceSimulatorDual::ReadData()
{
    char* buffer = (char*)m_bufferOut;
    int nsize = m_nDataSize*sizeof(qint16);
    QFile& file = (m_nProcessMode == DataProcessor::PM_Reference? m_fileReference:m_file);
    QFile& file2 = (m_nProcessMode == DataProcessor::PM_Reference? m_fileReference2:m_file2);
    if (file.atEnd())
    {
        file.seek(SEEK_OFFSET);
     //   qDebug() << "end of file. rewinding.";
    }
    if (file2.atEnd())
        file2.seek(SEEK_OFFSET);
    bool bSuccess = (file.read(buffer, nsize) == nsize);
    bSuccess = (file2.read(buffer+nsize, nsize) == nsize && bSuccess);
    for (int i = 0; i < m_nDataSize/2; i++)
    {
        qint16 temp = *(m_bufferOut+m_nDataSize+i);
        *(m_bufferOut+m_nDataSize+i) = *(m_bufferOut+m_nDataSize+m_nDataSize-i-1);
        *(m_bufferOut+m_nDataSize+m_nDataSize-i-1) = temp;
    }
    file.seek(file.pos()+2048*1000*sizeof(qint16)-nsize);
    file2.seek(file2.pos()+2048*1000*sizeof(qint16)-nsize);
    return bSuccess;
}
