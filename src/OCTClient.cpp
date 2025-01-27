#include "OCTClient.h"
#include <QDebug>
#include <QUuid>

OCTClient::OCTClient(const QString &url, QObject *parent)
    : QObject(parent), m_url(url), m_strId(QUuid::createUuid().toString()),
      m_bReconnecting(false)
{
    m_webSocket = new QWebSocket("", QWebSocketProtocol::VersionLatest, this);
    connect(m_webSocket, SIGNAL(connected()), SLOT(OnConnected()));
    connect(m_webSocket, SIGNAL(disconnected()), SLOT(OnDisconnected()), Qt::QueuedConnection);
    connect(m_webSocket, SIGNAL(error(QAbstractSocket::SocketError)), SLOT(OnError()));
    connect(m_webSocket, SIGNAL(textMessageReceived(QString)),
            SLOT(OnTextMessageReceived(QString)), Qt::UniqueConnection);
    connect(this, SIGNAL(ConnectRequested()), SLOT(DoConnect()));
    connect(this, SIGNAL(DisconnectRequested()), m_webSocket, SLOT(close()));
}

OCTClient::~OCTClient()
{
    m_webSocket->deleteLater();
}

void OCTClient::OnConnected()
{
    m_bReconnecting = false;
    qDebug() << "Connected to server at" << m_url;

    // just connected, send id string to subcribe
    SendMessage(QString("client_id:%1").arg(m_strId));
    emit Connected(true);
}

void OCTClient::OnTextMessageReceived(const QString& message)
{
//    qDebug() << "Message received: " << message;
    if (message.toLower() == "start oct")
        emit ScanRequested(false);
    else if (message.toLower() == "start oct2")  // use 2nd angle
        emit ScanRequested(true);
}

void OCTClient::OnError()
{
    m_bReconnecting = false;
    qDebug() << m_webSocket->errorString();
    emit Error(m_webSocket->errorString());
}

void OCTClient::SendMessage(const QString &message)
{
    m_webSocket->sendTextMessage(message);
}

void OCTClient::Connect(const QString &url)
{
    if (!url.isEmpty())
        m_url = url;
    else
        m_bReconnecting = true;
    emit ConnectRequested();
}

void OCTClient::DoConnect()
{
    m_webSocket->open(QUrl(m_url));
}

void OCTClient::OnDisconnected()
{
    m_bReconnecting = false;
    qDebug() << "Disconnected from server";
    emit Disconnected();
    emit Connected(false);
}

void OCTClient::Disconnect()
{
    emit DisconnectRequested();
}

bool OCTClient::IsConnected()
{
    return (m_webSocket->state() == QAbstractSocket::ConnectedState);
}
