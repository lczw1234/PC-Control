#pragma once
#include <QObject>
#include <QTcpSocket>
#include <QAbstractSocket>
#include <QTimer>
#include <QString>

class WiFiConnection : public QObject
{
    Q_OBJECT
public:
    explicit WiFiConnection(QObject *parent = nullptr);
    ~WiFiConnection();

    void connectToDevice(const QString &host, quint16 port);
    void disconnectFromDevice();
    void sendData(const QByteArray &data);

    bool isConnected() const;
    QString hostAddress() const { return m_host; }
    quint16 hostPort() const    { return m_port; }

signals:
    void connected();
    void disconnected();
    void dataReceived(const QByteArray &data);
    void connError(const QString &msg);
    void connectionStateChanged(bool connected);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onError(QAbstractSocket::SocketError socketError);
    void onHeartbeatTimeout();

private:
    QTcpSocket *m_socket   = nullptr;
    QTimer     *m_heartbeat = nullptr;
    QString     m_host;
    quint16     m_port     = 0;
    QByteArray  m_buffer;
    bool        m_userDisconnect = false;
};
