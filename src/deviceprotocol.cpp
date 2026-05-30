#include "deviceprotocol.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>

DeviceProtocol::DeviceProtocol(QObject *parent) : QObject(parent) {}

SensorData DeviceProtocol::parse(const QByteArray &data)
{
    SensorData sd = {};

    // Debug: print raw data
    qDebug() << "[Parse] Raw data:" << data;

    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(data, &err);
    if (err.error != QJsonParseError::NoError) {
        qDebug() << "[Parse] JSON error:" << err.errorString() << "at offset" << err.offset;
        emit parseError(tr("JSON解析错误: ") + err.errorString());
        return sd;
    }

    QJsonObject obj = doc.object();
    qDebug() << "[Parse] type =" << obj.value("type").toString();

    // ── 处理时间响应 ──
    if (obj.value("type").toString() == "time") {
        if (obj.contains("t")) {
            qint64 t = obj.value("t").toVariant().toLongLong();
            QDateTime dt = QDateTime::fromMSecsSinceEpoch(t);
            if (dt.isValid()) {
                qDebug() << "[Parse] time received:" << dt.toString("yyyy-MM-dd HH:mm:ss");
                emit timeReceived(dt);
            }
        }
        return sd;   // 返回无效的 SensorData，不继续解析为传感器数据
    }

    if (obj.value("type").toString() != "status") {
        qDebug() << "[Parse] type mismatch, got:" << obj.value("type").toString();
        return sd;
    }

    // Debug: print all values
    qDebug() << "[Parse] temp =" << obj.value("temp").toDouble(0.0);
    qDebug() << "[Parse] humi =" << obj.value("humi").toDouble(0.0);
    qDebug() << "[Parse] light =" << obj.value("light").toDouble(0.0);

    sd.temperature = (float)obj.value("temp").toDouble(0.0);
    sd.humidity    = (float)obj.value("humi").toDouble(0.0);
    sd.pressure    = (float)obj.value("pressure").toDouble(0.0);
    sd.co2         = (float)obj.value("co2").toDouble(0.0);
    sd.gas         = (float)obj.value("gas").toDouble(0.0);
    sd.light       = (float)obj.value("light").toDouble(0.0);
    sd.buzzer      = obj.value("buzzer").toInt(0) != 0;

    QJsonArray ledArr = obj.value("led").toArray();
    for (int i = 0; i < 2 && i < ledArr.size(); i++) {
        sd.led[i] = ledArr[i].toInt(0) != 0;
    }
    QJsonArray relayArr = obj.value("relay").toArray();
    for (int i = 0; i < 4 && i < relayArr.size(); i++) {
        sd.relay[i] = relayArr[i].toInt(0) != 0;
    }

    sd.valid = true;
    qDebug() << "[Parse] SUCCESS, valid =" << sd.valid;
    return sd;
}

QByteArray DeviceProtocol::buildLedCmd(int id, bool on)
{
    QJsonObject obj;
    obj["cmd"] = "set";
    obj["dev"] = "led";
    obj["id"]  = id;
    obj["val"] = on ? 1 : 0;
    return QJsonDocument(obj).toJson(QJsonDocument::Compact) + "\n";
}

QByteArray DeviceProtocol::buildRelayCmd(int id, bool on)
{
    QJsonObject obj;
    obj["cmd"] = "set";
    obj["dev"] = "relay";
    obj["id"]  = id;
    obj["val"] = on ? 1 : 0;
    return QJsonDocument(obj).toJson(QJsonDocument::Compact) + "\n";
}

QByteArray DeviceProtocol::buildBuzzerCmd(bool on)
{
    QJsonObject obj;
    obj["cmd"] = "set";
    obj["dev"] = "buzzer";
    obj["val"] = on ? 1 : 0;
    return QJsonDocument(obj).toJson(QJsonDocument::Compact) + "\n";
}

QByteArray DeviceProtocol::buildQueryCmd()
{
    QJsonObject obj;
    obj["cmd"] = "query";
    return QJsonDocument(obj).toJson(QJsonDocument::Compact) + "\n";
}

QByteArray DeviceProtocol::buildGetTimeCmd()
{
    QJsonObject obj;
    obj["cmd"] = "getTime";
    return QJsonDocument(obj).toJson(QJsonDocument::Compact) + "\n";
}
