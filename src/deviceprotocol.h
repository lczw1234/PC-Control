#pragma once
#include <QObject>
#include <QByteArray>
#include <QString>
#include <QDateTime>

/*
 * 通信协议约定（JSON over TCP，UTF-8）
 *
 * 上位机 → 设备（控制命令）:
 *   {"cmd":"set","dev":"led","id":1,"val":1}
 *   {"cmd":"set","dev":"relay","id":1,"val":0}
 *   {"cmd":"set","dev":"buzzer","val":1}
 *   {"cmd":"query"}
 *   {"cmd":"getTime"}
 *
 * 设备 → 上位机（状态上报）:
 *   {"type":"status","led":[1,0],"relay":[0,0,0,0],
 *    "buzzer":0,"temp":25.3,"humi":60.1,
 *    "pressure":101.3,"co2":412,"gas":280,"light":850}
 *
 * 设备 → 上位机（时间响应）:
 *   {"type":"time","t":1234567890000}
 *   t 为 Unix 毫秒时间戳
 */

struct SensorData {
    float temperature  = 0.0f;
    float humidity     = 0.0f;
    float pressure     = 0.0f;
    float co2          = 0.0f;
    float gas          = 0.0f;
    float light        = 0.0f;

    bool led[2];
    bool relay[4];
    bool buzzer    = false;

    bool valid = false;
};

class DeviceProtocol : public QObject
{
    Q_OBJECT
public:
    explicit DeviceProtocol(QObject *parent = nullptr);

    SensorData parse(const QByteArray &data);

    QByteArray buildLedCmd(int id, bool on);
    QByteArray buildRelayCmd(int id, bool on);
    QByteArray buildBuzzerCmd(bool on);
    QByteArray buildQueryCmd();
    QByteArray buildGetTimeCmd();

signals:
    void parseError(const QString &msg);
    void timeReceived(const QDateTime &deviceTime);
};
