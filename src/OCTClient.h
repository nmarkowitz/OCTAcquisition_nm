#ifndef OCTCLIENT_H
#define OCTCLIENT_H

#include <QObject>
#include <QWebSocket>

class OCTClient : public QObject
{
    Q_OBJECT
public:
    explicit OCTClient(const QString &url = "", QObject *parent = 0);
    ~OCTClient();

    QString GetUrl()
    {
        return m_url;
    }

    bool IsConnected();
    bool IsReconnecting()
    {
        return m_bReconnecting;
    }

signals:
    void Connected(bool bConnected = true);
    void Disconnected();
    void ScanRequested(bool b2ndAngle = false);
    void Error(const QString& error_msg);

    void ConnectRequested();
    void DisconnectRequested();
    void TextMessageRequested(const QString& msg);

public slots:
    void Connect(const QString& url = "");
    void SendMessage(const QString& message);
    void Disconnect();
    virtual void OnConnected();
    virtual void OnDisconnected();
    void OnError();
    virtual void OnTextMessageReceived(const QString& message);

protected slots:
    void DoConnect();

protected:
    QWebSocket* m_webSocket;
    QString m_url;
    QString m_strId;
    bool    m_bReconnecting;
};

#endif // OCTCLIENT_H
