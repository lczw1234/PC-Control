#include "devicemanager.h"
#include <algorithm>

const QString DeviceManager::SETTINGS_GROUP = "DeviceManager";

DeviceManager::DeviceManager(QObject *parent)
    : QObject(parent)
{
    load();
}

void DeviceManager::addDevice(const DeviceConfig &cfg)
{
    if (!cfg.isValid()) return;
    m_devices.append(cfg);
    save();
    emit deviceListChanged();
}

bool DeviceManager::updateDevice(int index, const DeviceConfig &cfg)
{
    if (index < 0 || index >= m_devices.size()) return false;
    if (!cfg.isValid()) return false;
    m_devices[index] = cfg;
    save();
    emit deviceListChanged();
    return true;
}

bool DeviceManager::removeDevice(int index)
{
    if (index < 0 || index >= m_devices.size()) return false;
    m_devices.removeAt(index);
    save();
    emit deviceListChanged();
    return true;
}

void DeviceManager::moveUp(int index)
{
    if (index <= 0 || index >= m_devices.size()) return;
    std::swap(m_devices[index - 1], m_devices[index]);
    save();
    emit deviceListChanged();
}

void DeviceManager::moveDown(int index)
{
    if (index < 0 || index >= m_devices.size() - 1) return;
    std::swap(m_devices[index], m_devices[index + 1]);
    save();
    emit deviceListChanged();
}

DeviceConfig DeviceManager::deviceAt(int index) const
{
    if (index < 0 || index >= m_devices.size())
        return DeviceConfig();
    return m_devices[index];
}

void DeviceManager::load()
{
    m_devices.clear();
    QSettings settings;
    settings.beginGroup(SETTINGS_GROUP);

    int size = settings.beginReadArray("devices");
    for (int i = 0; i < size; i++) {
        settings.setArrayIndex(i);
        DeviceConfig cfg;
        cfg.name = settings.value("name").toString();
        cfg.ip   = settings.value("ip").toString();
        cfg.port = (quint16)settings.value("port", 8080).toUInt();
        if (cfg.isValid())
            m_devices.append(cfg);
    }
    settings.endArray();
    settings.endGroup();

    // 如果没有任何设备，添加一个默认示例
    if (m_devices.isEmpty()) {
        DeviceConfig def;
        def.name = "默认设备";
        def.ip   = "192.168.4.1";
        def.port = 333;
        m_devices.append(def);
        save();
    }
}

void DeviceManager::save()
{
    QSettings settings;
    settings.beginGroup(SETTINGS_GROUP);
    settings.beginWriteArray("devices", m_devices.size());
    for (int i = 0; i < m_devices.size(); i++) {
        settings.setArrayIndex(i);
        settings.setValue("name", m_devices[i].name);
        settings.setValue("ip",   m_devices[i].ip);
        settings.setValue("port", m_devices[i].port);
    }
    settings.endArray();
    settings.endGroup();
}
