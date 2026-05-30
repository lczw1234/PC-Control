#pragma once
#include <QObject>
#include <QString>
#include <QList>
#include <QSettings>

// 单个设备配置
struct DeviceConfig
{
    QString name;     // 自定义名称，如 "客厅ESP32"、"卧室模块"
    QString ip;       // IP 地址
    quint16 port = 8080;     // 端口号

    bool isValid() const { return !name.isEmpty() && !ip.isEmpty() && port > 0; }
};

// 设备管理器：增删改查 + 持久化（QSettings）
class DeviceManager : public QObject
{
    Q_OBJECT
public:
    explicit DeviceManager(QObject *parent = nullptr);

    // 获取所有设备
    const QList<DeviceConfig> &devices() const { return m_devices; }

    // 增删改
    void addDevice(const DeviceConfig &cfg);
    bool updateDevice(int index, const DeviceConfig &cfg);
    bool removeDevice(int index);
    void moveUp(int index);
    void moveDown(int index);

    // 通过索引获取
    DeviceConfig deviceAt(int index) const;
    int count() const { return m_devices.size(); }
    bool isEmpty() const { return m_devices.isEmpty(); }

    // 持久化
    void load();
    void save();

signals:
    void deviceListChanged();

private:
    QList<DeviceConfig> m_devices;
    static const QString SETTINGS_GROUP;
};
