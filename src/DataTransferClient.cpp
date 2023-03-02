#include "DataTransferClient.h"
#include <QDataStream>
#include <QFile>
#include <QBuffer>
#include <QFileInfo>
#include <QDebug>

DataTransferClient::DataTransferClient(const QString &url, QObject *parent)
    : OCTClient(url, parent)
{
    connect(this, SIGNAL(QueueCheckingRequested()), SLOT(CheckQueue()));
}

void DataTransferClient::OnTextMessageReceived(const QString &message)
{
//    OCTClient::OnTextMessageReceived(message);

    if (message == "transfer completed")
    {
        if (!m_listFileQueues.isEmpty())
            m_listFileQueues.removeFirst();
        emit QueueCheckingRequested();
    }
}

void DataTransferClient::ClearQueue()
{
    m_listFileQueues.clear();
}

void DataTransferClient::OnConnected()
{
    OCTClient::OnConnected();
    if (!m_listFileQueues.isEmpty())
        emit QueueCheckingRequested();
}

void DataTransferClient::SendFiles(const QStringList &filelist)
{
    m_listFileQueues << filelist;
    if (m_listFileQueues.size() == 1)
        emit QueueCheckingRequested();
}

void DataTransferClient::CheckQueue()
{
    if (!m_listFileQueues.isEmpty() && IsConnected())
    {
        QStringList files = m_listFileQueues[0];
        QByteArray data;
        QBuffer buffer(&data);
        QDataStream out(&buffer);
        buffer.open(QIODevice::WriteOnly);
        int blockSize = 20000000;
        foreach (QString fn, files)
        {
            data.clear();
            buffer.reset();
            QFile file(fn);
            file.open(QIODevice::ReadOnly);
            int nDataType = 1;
            QString filename = QFileInfo(fn).fileName();
            out << nDataType << filename;
            QByteArray ba = file.read(blockSize);
            out << ba;
            while (!ba.isEmpty())
            {
                m_webSocket->sendBinaryMessage(data);
                nDataType = 2;
                data.clear();
                buffer.reset();
                ba = file.read(blockSize);
                out << nDataType << ba;
            }
            data.clear();
            buffer.reset();
            nDataType = 0;
            out << nDataType;
            m_webSocket->sendBinaryMessage(data);
        }
        qDebug() << QString("%1 file(s) sent").arg(files.size());
    }
}

void DataTransferClient::OnDisconnected()
{
    m_webSocket->abort();
    m_webSocket->close();

    OCTClient::OnDisconnected();

    if (!m_listFileQueues.isEmpty() && !IsReconnecting())
        Connect();
}
