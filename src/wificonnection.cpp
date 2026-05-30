#include "wificonnection.h"
#include <QDebug>

WiFiConnection::WiFiConnection(QObject *parent) : QObject(parent)
{
    m_socket = new QTcpSocket(this);

    connect(m_socket, &QTcpSocket::connected,    this, &WiFiConnection::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &WiFiConnection::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead,    this, &WiFiConnection::onReadyRead);
    connect(m_socket, SIGNAL(error(QAbstractSocket::SocketError)),
            this, SLOT(onError(QAbstractSocket::SocketError)));

    // 心跳定时器，30s 发一次 query 保活
    m_heartbeat = new QTimer(this);
    m_heartbeat->setInterval(30000);
    connect(m_heartbeat, &QTimer::timeout, this, &WiFiConnection::onHeartbeatTimeout);
}

WiFiConnection::~WiFiConnection()
{
    disconnectFromDevice();
}

void WiFiConnection::connectToDevice(const QString &host, quint16 port)
{
    if (m_socket->state() != QAbstractSocket::UnconnectedState) {
        m_socket->abort();
    }
    m_host = host;
    m_port = port;
    m_userDisconnect = false;
    m_buffer.clear();
    m_socket->connectToHost(host, port);
}

void WiFiConnection::disconnectFromDevice()
{
    m_userDisconnect = true;
    m_heartbeat->stop();
    if (m_socket->state() != QAbstractSocket::UnconnectedState) {
        m_socket->disconnectFromHost();
        if (!m_socket->waitForDisconnected(2000)) {
            m_socket->abort();
        }
    }
}

void WiFiConnection::sendData(const QByteArray &data)
{
    if (m_socket->state() == QAbstractSocket::ConnectedState) {
        m_socket->write(data);
        m_socket->flush();
    }
}

bool WiFiConnection::isConnected() const
{
    return m_socket->state() == QAbstractSocket::ConnectedState;
}

void WiFiConnection::onConnected()
{
    m_heartbeat->start();
    emit connected();
    emit connectionStateChanged(true);
    qDebug() << "[WiFi] Connected to" << m_host << ":" << m_port;
}

void WiFiConnection::onDisconnected()
{
    m_heartbeat->stop();
    emit disconnected();
    emit connectionStateChanged(false);
    qDebug() << "[WiFi] Disconnected";
}

void WiFiConnection::onReadyRead()
{
    m_buffer += m_socket->readAll();

    // 按换行符切分数据包（协议每条命令以 \n 结尾）
    while (true) {
        int idx = m_buffer.indexOf('\n');
        if (idx < 0) break;
        QByteArray packet = m_buffer.left(idx).trimmed();
        m_buffer = m_buffer.mid(idx + 1);
        if (!packet.isEmpty()) {
            emit dataReceived(packet);
        }
    }
}

void WiFiConnection::onError(QAbstractSocket::SocketError err)
{
    Q_UNUSED(err)
    if (!m_userDisconnect) {
        emit connError(m_socket->errorString());
    }
}

void WiFiConnection::onHeartbeatTimeout()
{
    // 发送心跳 query 命令
    QByteArray hb = "{\"cmd\":\"query\"}\n";
    sendData(hb);
}
