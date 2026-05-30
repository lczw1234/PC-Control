#include "mainwindow.h"
#include "titlebar.h"
#include "devicemanagedialog.h"
#include <QApplication>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QComboBox>
#include <QSplitter>
#include <QGroupBox>
#include <QFrame>
#include <QStatusBar>
#include <QFont>
#include <QIcon>
#include <QPixmap>
#include <QMessageBox>
#include <QDateTime>
#include <QTimer>

MainWindow::MainWindow(QWidget *parent):QMainWindow(parent)
{
    m_wifi           = new WiFiConnection(this);
    m_protocol       = new DeviceProtocol(this);
    m_deviceMgr      = new DeviceManager(this);
    m_sensorDataMgr  = new SensorDataManager(this);

    // 数据存储在 .pro 根目录的 data/ 文件夹
    m_sensorDataMgr->setDataDir(QCoreApplication::applicationDirPath() + "/data");

    // 设备时间同步信号
    connect(m_sensorDataMgr, &SensorDataManager::deviceTimeSynced,
            this, [this](const QDateTime &time) {
        m_logWidget->appendLog(
            QString("网络时间同步成功: %1").arg(time.toString("yyyy-MM-dd HH:mm:ss")), "ok");
        updateStatusBar(QString("网络时间已同步: %1").arg(time.toString("yyyy-MM-dd HH:mm:ss")), true);
    });

    // 协议层时间响应 → 数据管理器同步
    connect(m_protocol, &DeviceProtocol::timeReceived,
            m_sensorDataMgr, &SensorDataManager::syncTimeFromDevice);

    // 数据清理信号
    connect(m_sensorDataMgr, &SensorDataManager::dataCleaned,
            this, [this](qint64 bytes) {
        m_logWidget->appendLog(
            QString("数据目录超限，已自动清理 %1").arg(m_sensorDataMgr->dataDirSizeFormatted()), "warn");
    });

    m_refreshTimer = new QTimer(this);
    m_refreshTimer->setInterval(5000);

    buildUi();

    // ── 信号槽 ──
    connect(m_wifi, &WiFiConnection::connectionStateChanged,this, &MainWindow::onConnectionStateChanged);
    connect(m_wifi, &WiFiConnection::dataReceived,this, &MainWindow::onDataReceived);
    connect(m_wifi, &WiFiConnection::connError,this, &MainWindow::onConnError);
    connect(m_refreshTimer, &QTimer::timeout, this, &MainWindow::onRefreshTimeout);
    connect(m_controlWidget, &ControlWidget::ledChanged,   this, &MainWindow::onLedChanged);
    connect(m_controlWidget, &ControlWidget::relayChanged, this, &MainWindow::onRelayChanged);
    connect(m_controlWidget, &ControlWidget::buzzerChanged, this, &MainWindow::onBuzzerChanged);

    // 设备列表变化时刷新下拉框
    connect(m_deviceMgr, &DeviceManager::deviceListChanged,this, &MainWindow::refreshDeviceCombo);
    // 初始填充下拉框
    refreshDeviceCombo();
}

MainWindow::~MainWindow()
{
    // 退出前确保缓存数据写入磁盘
    m_sensorDataMgr->flush();
    m_wifi->disconnectFromDevice();
}


// ─────────────────────────────────────────────────────────────────

//  拖拽窗口

// ─────────────────────────────────────────────────────────────────

void MainWindow::mousePressEvent(QMouseEvent *event)

{

    if (event->button() == Qt::LeftButton) {

        // 只在标题栏区域或窗口未最大化时拖拽

        m_dragging = true;

        m_dragPos = event->globalPos() - frameGeometry().topLeft();

        event->accept();

    }

}



void MainWindow::mouseMoveEvent(QMouseEvent *event)

{

    if (m_dragging && (event->buttons() & Qt::LeftButton)) {

        if (isMaximized()) {

            // 从最大化状态下拖出：先还原窗口

            setWindowState(Qt::WindowNoState);

            // 让鼠标位于标题栏中央

            m_dragPos = QPoint(width() / 2, m_titleBar->height() / 2);

        }

        move(event->globalPos() - m_dragPos);

        event->accept();

    }

}



void MainWindow::mouseReleaseEvent(QMouseEvent *event)

{

    m_dragging = false;

    event->accept();

}



void MainWindow::mouseDoubleClickEvent(QMouseEvent *event)

{

    // 只在标题栏区域双击才切换最大化

    if (event->y() <= m_titleBar->height()) {

        if (isMaximized()) {

            showNormal();

        } else {

            showMaximized();

        }

    }

}



// ─────────────────────────────────────────────────────────────────

//  UI 构建

// ─────────────────────────────────────────────────────────────────

void MainWindow::buildUi()

{

    // ★ 隐藏系统标题栏，无边框

    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowMinMaxButtonsHint);

    setWindowTitle("智能监控上位机 v2.0");

    setMinimumSize(1100, 720);

    resize(1280, 800);



    // 设置窗口图标

    QPixmap appIcon(":/appicon.svg");

    if (!appIcon.isNull()) {

        setWindowIcon(QIcon(appIcon));

    }



    // ═══════════════════════════════════════════════════════════

    //  全局样式：白色 + 嫩绿色主题

    // ═══════════════════════════════════════════════════════════

    setStyleSheet(

        "QMainWindow { background: #f0faf4; }"

        "QWidget#centralWidget { background: #f0faf4; }"

        "QLabel { color: #1a3c2a; }"

        "QLineEdit, QSpinBox {"

        "  background: #ffffff; color: #1a3c2a;"

        "  border: 1px solid #a8d8ba; border-radius: 8px;"

        "  padding: 5px 10px;"

        "  selection-background-color: #2ecc71; selection-color: #fff;"

        "}"

        "QLineEdit:focus, QSpinBox:focus {"

        "  border: 1.5px solid #2ecc71; background: #e8f8f0;"

        "}"

        "QLineEdit::placeholder { color: #8ab89a; }"

        "QSplitter::handle { background: #c8ecd5; width: 4px; }"

        "QSplitter::handle:hover { background: #2ecc71; }"

        "QScrollBar:vertical {"

        "  background: #f0faf4; width: 8px; border-radius: 4px;"

        "}"

        "QScrollBar::handle:vertical {"

        "  background: #a8d8ba; border-radius: 4px; min-height: 20px;"

        "}"

        "QScrollBar::handle:vertical:hover { background: #2ecc71; }"

        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"

        "QMessageBox { background: #f0faf4; }"

        "QMessageBox QLabel { color: #1a3c2a; }"

        "QMessageBox QPushButton {"

        "  background: #2ecc71; color: #fff; border-radius: 6px;"

        "  padding: 6px 24px; border: none; font-weight: bold;"

        "}"

        "QMessageBox QPushButton:hover { background: #27ae60; }"

    );



    auto *central = new QWidget(this);

    central->setObjectName("centralWidget");

    setCentralWidget(central);



    auto *mainLayout = new QVBoxLayout(central);

    mainLayout->setContentsMargins(0, 0, 0, 0);

    mainLayout->setSpacing(0);



    // ── 自定义标题栏 ──────────────────────────────────────────

    m_titleBar = new TitleBar(central);

    connect(m_titleBar, &TitleBar::minimizeClicked, this, [this]() {

        showMinimized();

    });

    connect(m_titleBar, &TitleBar::maximizeClicked, this, [this]() {

        if (isMaximized()) {

            showNormal();

        } else {

            showMaximized();

        }

    });

    connect(m_titleBar, &TitleBar::closeClicked, this, [this]() {

        // 退出前确认

        QMessageBox::StandardButton ret = QMessageBox::question(

            this, "退出确认",

            "确定要退出 IoT 智能监控上位机吗？",

            QMessageBox::Yes | QMessageBox::No,

            QMessageBox::No

        );

        if (ret == QMessageBox::Yes) {

            close();

        }

    });

    mainLayout->addWidget(m_titleBar);



    // ── 内容区（带边距） ──────────────────────────────────────

    auto *contentWidget = new QWidget(central);

    auto *contentLayout = new QVBoxLayout(contentWidget);

    contentLayout->setContentsMargins(16, 12, 16, 12);

    contentLayout->setSpacing(12);



    // ── 连接配置区 ──────────────────────────────────────────────

    auto *connBox = new QGroupBox("📡  WiFi 连接配置", contentWidget);

    connBox->setStyleSheet(

        "QGroupBox {"

        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:1, "

        "    stop:0 #f6fff4, stop:1 #ffffff);"

        "  border-radius: 12px;"

        "  border: 1px solid #9ee4b6;"

        "  margin-top: 12px;"

        "  color: #1f5e36;"

        "  font-size: 12px;"

        "  font-weight: bold;"

        "}"

        "QGroupBox::title {"

        "  subcontrol-origin: margin;"

        "  left: 14px;"

        "  padding: 0 6px;"

        "}"

    );

    auto *connLayout = new QHBoxLayout(connBox);

    connLayout->setContentsMargins(14, 10, 14, 10);

    connLayout->setSpacing(12);



    // 设备选择下拉框

    m_deviceCombo = new QComboBox(connBox);

    m_deviceCombo->setMinimumWidth(200);

    m_deviceCombo->setFixedHeight(36);

    m_deviceCombo->setStyleSheet(

        "QComboBox {"

        "  background: #ffffff; color: #1f5e36;"

        "  border: 1px solid #c7f1d4; border-radius: 8px;"

        "  padding: 0 10px; font-size: 12px;"

        "}"

        "QComboBox:focus { border: 1.5px solid #3dc57a; background: #ecfff4; }"

        "QComboBox::drop-down {"

        "  border: none; width: 30px;"

        "  subcontrol-origin: padding; subcontrol-position: right center;"

        "}"

        "QComboBox::down-arrow { image: none; border-left: 5px solid transparent;"

        "  border-right: 5px solid transparent; border-top: 6px solid #1f5e36;"

        "  margin-right: 8px;"

        "}"

        "QComboBox QAbstractItemView {"

        "  background: #ffffff; color: #1f5e36; border: 1px solid #c7f1d4;"

        "  border-radius: 8px; selection-background-color: #a6f0c8;"

        "  padding: 4px;"

        "}"

        "QComboBox QAbstractItemView::item {"

        "  padding: 6px 10px; min-height: 28px;"

        "}"

    );



    // 设备信息标签

    m_deviceInfoLabel = new QLabel("", connBox);

    m_deviceInfoLabel->setStyleSheet("color:#5a9a78; font-size:13px; font-family:'Consolas'; font-weight:600;");



    // 设备管理按钮

    m_manageBtn = new QPushButton("⚙ 管理", connBox);

    m_manageBtn->setFixedSize(80, 36);

    m_manageBtn->setCursor(Qt::PointingHandCursor);

    m_manageBtn->setStyleSheet(

        "QPushButton {"

        "  background: #f3fff5; color: #1f5e36; border: 1px solid #b9e7c6;"

        "  border-radius: 8px; font-weight: bold; font-size: 12px;"

        "}"

        "QPushButton:hover { background: #d6ffe5; color: #135231; }"

        "QPushButton:pressed { background: #a2d9b3; }"

    );



    // 连接按钮

    m_connectBtn = new QPushButton("连 接", connBox);

    m_connectBtn->setFixedSize(100, 36);

    m_connectBtn->setStyleSheet(

        "QPushButton {"

        "  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #b9f3cd, stop:1 #86e7a6);"

        "  color: #ffffff;"

        "  border-radius: 10px;"

        "  font-weight: bold;"

        "  border: none;"

        "  letter-spacing: 1px;"

        "  font-size: 13px;"

        "}"

        "QPushButton:hover {"

        "  background: #9de7b5;"

        "}"

        "QPushButton:pressed {"

        "  background: #6fca8f;"

        "}"

        "QPushButton:disabled { background: #e4f9ec; color: #8ab89a; }"

    );



    // 连接状态

    m_connStatus = new QLabel("● 未连接", connBox);

    m_connStatus->setStyleSheet("color:#9de7b5; font-size: 12px; font-weight:bold;");



    connLayout->addWidget(m_deviceCombo);

    connLayout->addWidget(m_deviceInfoLabel);

    connLayout->addWidget(m_manageBtn);

    connLayout->addWidget(m_connectBtn);

    connLayout->addWidget(m_connStatus);

    connLayout->addStretch();

    contentLayout->addWidget(connBox);



    connect(m_connectBtn, &QPushButton::clicked, this, &MainWindow::onConnectClicked);

    connect(m_manageBtn,  &QPushButton::clicked, this, &MainWindow::onManageDevices);

    connect(m_deviceCombo, SIGNAL(currentIndexChanged(int)),

            this, SLOT(onDeviceSelectionChanged(int)));



    // ── 标签页容器 ──────────────────────────────────────────────

    m_tabWidget = new QTabWidget(contentWidget);

    m_tabWidget->setStyleSheet(

        "QTabWidget::pane {"

        "  border: 1px solid #a8d8ba;"

        "  border-radius: 10px;"

        "  background: #f8fffe;"

        "  top: -1px;"

        "}"

        "QTabBar::tab {"

        "  background: #e8f8f0;"

        "  color: #5a9a78;"

        "  border: 1px solid #a8d8ba;"

        "  border-bottom: none;"

        "  border-top-left-radius: 8px;"

        "  border-top-right-radius: 8px;"

        "  padding: 8px 20px;"

        "  margin-right: 4px;"

        "  font-weight: bold;"

        "  font-size: 12px;"

        "}"

        "QTabBar::tab:selected {"

        "  background: #f8fffe;"

        "  color: #1a3c2a;"

        "  border-color: #2ecc71;"

        "}"

        "QTabBar::tab:hover:!selected {"

        "  background: #c8ecd5;"

        "  color: #2d6a4f;"

        "}"

    );



    // ══ 标签页 1: 实时监控（原有内容） ══

    auto *realtimePage = new QWidget();

    auto *splitter = new QSplitter(Qt::Horizontal, realtimePage);

    splitter->setHandleWidth(6);

    splitter->setStyleSheet(

        "QSplitter::handle { background: #c8ecd5; width: 4px; }"

        "QSplitter::handle:hover { background: #2ecc71; }"

    );



    // 左：传感器

    auto *leftPanel = new QWidget(splitter);

    auto *leftLayout = new QVBoxLayout(leftPanel);

    leftLayout->setContentsMargins(12, 12, 6, 12);

    leftLayout->setSpacing(8);

    auto *sensorTitle = new QLabel("📊  环境监控", leftPanel);

    sensorTitle->setStyleSheet("color:#2d6a4f; font-size:11px; font-weight:bold; letter-spacing:1px;");

    m_sensorWidget = new SensorWidget(leftPanel);

    leftLayout->addWidget(sensorTitle);

    leftLayout->addWidget(m_sensorWidget);

    leftLayout->addStretch();



    // 右：控制 + 日志

    auto *rightPanel = new QWidget(splitter);

    auto *rightLayout = new QVBoxLayout(rightPanel);

    rightLayout->setContentsMargins(6, 12, 12, 12);

    rightLayout->setSpacing(8);

    auto *ctrlTitle = new QLabel("🎛  设备控制", rightPanel);

    ctrlTitle->setStyleSheet("color:#2d6a4f; font-size:11px; font-weight:bold; letter-spacing:1px;");

    m_controlWidget = new ControlWidget(rightPanel);

    m_logWidget = new LogWidget(rightPanel);

    m_logWidget->setMinimumHeight(180);

    rightLayout->addWidget(ctrlTitle);

    rightLayout->addWidget(m_controlWidget);

    rightLayout->addWidget(m_logWidget, 1);



    splitter->addWidget(leftPanel);

    splitter->addWidget(rightPanel);

    splitter->setStretchFactor(0, 4);

    splitter->setStretchFactor(1, 6);



    auto *realtimeLayout = new QVBoxLayout(realtimePage);

    realtimeLayout->setContentsMargins(0, 0, 0, 0);

    realtimeLayout->addWidget(splitter);



    m_realtimeTabIndex = m_tabWidget->addTab(realtimePage, "📋 实时监控");

    // ══ 标签页 2: 历史数据 ══
    m_historyWidget = new HistoryWidget(m_sensorDataMgr, m_tabWidget);
    m_historyTabIndex = m_tabWidget->addTab(m_historyWidget, "📈 历史数据");

    contentLayout->addWidget(m_tabWidget, 1);



    mainLayout->addWidget(contentWidget, 1);



    // ── 状态栏 ──────────────────────────────────────────────────

    m_statusLabel = new QLabel("就绪", this);

    m_statusLabel->setStyleSheet("color:#5a9a78; font-size:11px; padding: 0 10px; font-family:'Consolas';");

    statusBar()->addWidget(m_statusLabel);

    statusBar()->setStyleSheet(

        "QStatusBar { background: #e8f8f0; border-top: 1px solid #c8ecd5; }"

    );



    m_logWidget->appendLog("上位机已启动，请配置 WiFi 模块后点击「连接」", "info");

}



// ─────────────────────────────────────────────────────────────────

//  设备选择与管理

// ─────────────────────────────────────────────────────────────────

void MainWindow::refreshDeviceCombo()

{

    QString currentText = m_deviceCombo->currentText();

    m_deviceCombo->clear();



    for (int i = 0; i < m_deviceMgr->count(); i++) {

        DeviceConfig cfg = m_deviceMgr->deviceAt(i);

        QString item = QString("%1  (%2:%3)")

                           .arg(cfg.name)

                           .arg(cfg.ip)

                           .arg(cfg.port);

        m_deviceCombo->addItem(item);

    }



    // 尝试恢复之前的选择

    int idx = m_deviceCombo->findText(currentText);

    if (idx >= 0) {

        m_deviceCombo->setCurrentIndex(idx);

    } else if (m_deviceCombo->count() > 0) {

        m_deviceCombo->setCurrentIndex(0);

    }



    onDeviceSelectionChanged(m_deviceCombo->currentIndex());

}



void MainWindow::onDeviceSelectionChanged(int index)

{

    if (index >= 0 && index < m_deviceMgr->count()) {

        DeviceConfig cfg = m_deviceMgr->deviceAt(index);

        m_deviceInfoLabel->setText(QString("IP: %1    端口: %2")

                                       .arg(cfg.ip)

                                       .arg(cfg.port));

    } else {

        m_deviceInfoLabel->setText("");

    }

}



void MainWindow::onManageDevices()

{

    DeviceManageDialog dialog(m_deviceMgr, this);

    dialog.exec();

}



// ─────────────────────────────────────────────────────────────────

//  连接逻辑

// ─────────────────────────────────────────────────────────────────

void MainWindow::onConnectClicked()

{

    if (m_connected) {

        m_refreshTimer->stop();

        m_wifi->disconnectFromDevice();

        m_connectBtn->setText("连 接");

        m_connectBtn->setStyleSheet(

            "QPushButton {"

            "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, "

            "    stop:0 #ffffff, stop:1 #b9f3cd);"

            "  color:#1f5e36; border-radius:10px; font-weight:bold; border:1px solid #c7f1d4; letter-spacing:2px;}"

            "QPushButton:hover {"

            "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, "

            "    stop:0 #e6fff0, stop:1 #1b5530);}"

            "QPushButton:pressed {"

            "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, "

            "    stop:0 #c7f1d4, stop:1 #1a3c2a);}"

        );

        m_logWidget->appendLog("用户主动断开连接", "warn");

    } else {

        int idx = m_deviceCombo->currentIndex();

        if (idx < 0 || idx >= m_deviceMgr->count()) {

            QMessageBox::warning(this, "提示", "没有可用的设备！\n请先点击「⚙ 管理」添加设备。");

            return;

        }

        DeviceConfig cfg = m_deviceMgr->deviceAt(idx);



        m_connectBtn->setEnabled(false);

        m_connStatus->setText("⏳ 连接中…");

        m_connStatus->setStyleSheet("color:#ffd666; font-size:12px;");

        m_logWidget->appendLog(

            QString("正在连接「%1」%2:%3 ...")

                .arg(cfg.name).arg(cfg.ip).arg(cfg.port), "info");

        m_wifi->connectToDevice(cfg.ip, cfg.port);

    }

}



void MainWindow::onConnectionStateChanged(bool connected)

{

    m_connected = connected;

    m_connectBtn->setEnabled(true);

    if (connected) {

        m_connStatus->setText("● 已连接");

        m_connStatus->setStyleSheet("color:#34d399; font-size:11px; font-weight:bold;");

        m_connectBtn->setText("断 开");

        m_connectBtn->setStyleSheet(

            "QPushButton {"

            "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, "

            "    stop:0 #ef4444, stop:1 #dc2626);"

            "  color:#fff; border-radius:10px; font-weight:bold; border:none; letter-spacing:2px;}"

            "QPushButton:hover {"

            "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, "

            "    stop:0 #f87171, stop:1 #ef4444);}"

            "QPushButton:pressed {"

            "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, "

            "    stop:0 #dc2626, stop:1 #b91c1c);}"

        );

        updateStatusBar("连接成功 ✓", true);

        m_logWidget->appendLog("连接成功！正在同步设备状态…", "ok");

        // 延迟1秒再发送查询，确保连接稳定

        QTimer::singleShot(1000, this, [this]() {

            if (m_connected) {

                sendCmd(m_protocol->buildQueryCmd());

                m_logWidget->appendLog("已发送状态查询命令", "info");

            }

        });

        m_refreshTimer->start();

        // 连接成功后向设备请求时间同步
        sendCmd(m_protocol->buildGetTimeCmd());
        m_logWidget->appendLog("已发送时间同步请求", "info");

    } else {

        m_connStatus->setText("● 已断开");

        m_connStatus->setStyleSheet("color:#4a4870; font-size:11px; font-weight:bold;");

        m_connectBtn->setText("连 接");

        m_connectBtn->setStyleSheet(

            "QPushButton {"

            "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, "

            "    stop:0 #ffffff, stop:1 #b9f3cd);"

            "  color:#1f5e36; border-radius:10px; font-weight:bold; border:1px solid #c7f1d4; letter-spacing:2px;}"

            "QPushButton:hover {"

            "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, "

            "    stop:0 #e6fff0, stop:1 #1b5530);}"

            "QPushButton:pressed {"

            "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, "

            "    stop:0 #c7f1d4, stop:1 #1a3c2a);}"

        );

        m_refreshTimer->stop();

        updateStatusBar("连接已断开", false);

        m_logWidget->appendLog("连接已断开", "warn");

        // 断开后重置控制面板状态为未可知

        m_controlWidget->resetState();

    }

}



void MainWindow::onDataReceived(const QByteArray &data)

{

    m_logWidget->appendRx(data);



    SensorData sd = m_protocol->parse(data);

    if (sd.valid) {

        m_sensorWidget->updateData(sd);

        m_controlWidget->syncState(sd);

        updateStatusBar(QString("最新更新: %1")

                            .arg(QDateTime::currentDateTime().toString("hh:mm:ss")), true);



        // Debug: log light value

        m_logWidget->appendLog(QString("Parsed: light=%.1f Lux").arg(sd.light), "ok");



        // 保存到历史数据管理器

        m_sensorDataMgr->addData(sd);



    }

}



void MainWindow::onConnError(const QString &msg)

{

    m_logWidget->appendLog("连接错误: " + msg, "error");

    updateStatusBar("错误: " + msg, false);

    m_connectBtn->setEnabled(true);

    m_connStatus->setText("● 连接失败");

    m_connStatus->setStyleSheet("color:#f87171; font-size:11px; font-weight:bold;");

}



void MainWindow::onRefreshTimeout()

{

    if (m_wifi->isConnected()) {

        sendCmd(m_protocol->buildQueryCmd());

    }

}



// ─────────────────────────────────────────────────────────────────

//  控制命令

// ─────────────────────────────────────────────────────────────────

void MainWindow::onLedChanged(int id, bool on)

{

    if (!m_connected) {

        m_logWidget->appendLog("未连接设备，操作无效", "warn");

        return;

    }

    auto cmd = m_protocol->buildLedCmd(id, on);

    sendCmd(cmd);

    m_logWidget->appendLog(QString("LED %1 → %2").arg(id).arg(on ? "ON" : "OFF"), "info");

}



void MainWindow::onRelayChanged(int id, bool on)

{

    if (!m_connected) {

        m_logWidget->appendLog("未连接设备，操作无效", "warn");

        return;

    }

    auto cmd = m_protocol->buildRelayCmd(id, on);

    sendCmd(cmd);

    QStringList relayNames = {"", "吸烟机", "空调", "饮水机", "窗户"};

    QString name = (id >= 1 && id <= 4) ? relayNames[id] : QString("继电器 %1").arg(id);

    m_logWidget->appendLog(QString("%1 → %2").arg(name).arg(on ? "ON" : "OFF"), "info");

}



void MainWindow::onBuzzerChanged(bool on)

{

    if (!m_connected) {

        m_logWidget->appendLog("未连接设备，操作无效", "warn");

        return;

    }

    auto cmd = m_protocol->buildBuzzerCmd(on);

    sendCmd(cmd);

    m_logWidget->appendLog(QString("蜂鸣器 → %1").arg(on ? "ON" : "OFF"), "info");

}



void MainWindow::sendCmd(const QByteArray &cmd)

{

    m_wifi->sendData(cmd);

    m_logWidget->appendTx(cmd);

}



void MainWindow::updateStatusBar(const QString &msg, bool ok)

{

    m_statusLabel->setText(msg);

    m_statusLabel->setStyleSheet(

        QString("color:%1; font-size:11px; padding:0 10px; font-family:'Consolas';")

            .arg(ok ? "#34d399" : "#f87171")

    );

}



