#pragma once
#include <QMainWindow>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QComboBox>
#include <QTimer>
#include <QSplitter>
#include <QTabWidget>
#include <QMouseEvent>
#include <QPoint>

#include "wificonnection.h"
#include "deviceprotocol.h"
#include "sensorwidget.h"
#include "controlwidget.h"
#include "logwidget.h"
#include "devicemanager.h"
#include "sensordatamanager.h"
#include "historywidget.h"

class TitleBar;  // 前向声明

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    // 拖拽窗口
    void mousePressEvent(QMouseEvent *event);
    void mouseMoveEvent(QMouseEvent *event);
    void mouseReleaseEvent(QMouseEvent *event);
    void mouseDoubleClickEvent(QMouseEvent *event);

private slots:
    void onConnectClicked();
    void onConnectionStateChanged(bool connected);
    void onDataReceived(const QByteArray &data);
    void onConnError(const QString &msg);
    void onRefreshTimeout();
    void onDeviceSelectionChanged(int index);
    void onManageDevices();

    // 控制命令槽
    void onLedChanged(int id, bool on);
    void onRelayChanged(int id, bool on);
    void onBuzzerChanged(bool on);

private:
    void buildUi();
    void sendCmd(const QByteArray &cmd);
    void updateStatusBar(const QString &msg, bool ok = true);
    void refreshDeviceCombo();

    // ── 自定义标题栏 ──
    TitleBar      *m_titleBar;

    // ── 连接区组件 ──
    QComboBox   *m_deviceCombo;
    QLabel      *m_deviceInfoLabel;
    QPushButton *m_connectBtn;
    QPushButton *m_manageBtn;
    QLabel      *m_connStatus;

    // ── 标签页 ──
    QTabWidget    *m_tabWidget;
    int            m_realtimeTabIndex = 0;
    int            m_historyTabIndex = 0;

    // ── 主要面板（实时监控标签页） ──
    SensorWidget   *m_sensorWidget;
    ControlWidget  *m_controlWidget;
    LogWidget      *m_logWidget;

    // ── 历史数据标签页 ──
    HistoryWidget  *m_historyWidget;

    // ── 状态栏 ──
    QLabel *m_statusLabel;

    // ── 业务对象 ──
    WiFiConnection     *m_wifi;
    DeviceProtocol     *m_protocol;
    DeviceManager      *m_deviceMgr;
    SensorDataManager *m_sensorDataMgr;
    QTimer             *m_refreshTimer;

    // ── 拖拽相关 ──
    bool    m_dragging = false;
    QPoint  m_dragPos;
    bool    m_connected = false;
};
