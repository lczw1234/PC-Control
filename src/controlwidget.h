#pragma once
#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include <QGroupBox>
#include "deviceprotocol.h"

// 单个设备控制按钮（开/关切换，显示状态颜色）
class DeviceButton : public QPushButton
{
    Q_OBJECT
public:
    explicit DeviceButton(const QString &label, const QString &icon, QWidget *parent = nullptr);
    void setState(bool on);
    bool state() const { return m_on; }
    QString deviceLabel() const { return m_label; }

signals:
    void toggled(bool on);   // 用户手动切换时触发

private:
    void refresh();
    bool m_on = false;
    QString m_label;
};

// 控制面板（LED×2 + 继电器×4 + 蜂鸣器×1）
// 继电器映射: id1=吸烟机, id2=空调, id3=饮水机, id4=窗户
class ControlWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ControlWidget(QWidget *parent = nullptr);

    // 根据设备上报状态同步按钮
    void syncState(const SensorData &data);

    // 重置所有按钮状态为OFF（断开连接时调用）
    void resetState();

signals:
    void ledChanged(int id, bool on);
    void relayChanged(int id, bool on);   // id: 1=吸烟机, 2=空调, 3=饮水机, 4=窗户
    void buzzerChanged(bool on);

private:
    DeviceButton *m_led[2];
    DeviceButton *m_relay[4];   // 吸烟机/空调/饮水机/窗户
    DeviceButton *m_buzzer;

    QGroupBox *makeGroup(const QString &title, QWidget *content);
};
