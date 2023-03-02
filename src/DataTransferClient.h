#ifndef DATATRANSFERCLIENT_H
#define DATATRANSFERCLIENT_H

#include "OCTClient.h"

class DataTransferClient : public OCTClient
{
    Q_OBJECT
public:
    explicit DataTransferClient(const QString &url = "", QObject *parent = 0);

    bool IsTransfering()
    {
        return !m_listFileQueues.isEmpty();
    }

signals:
    void QueueCheckingRequested();
public slots:
    void OnTextMessageReceived(const QString& message);
    void SendFiles(const QStringList& filelist);
    void CheckQueue();
    void ClearQueue();
    void OnConnected();
    void OnDisconnected();

private:
    QVector<QStringList>  m_listFileQueues;
};

#endif // DATATRANSFERCLIENT_H
