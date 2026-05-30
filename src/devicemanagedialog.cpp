#include "devicemanagedialog.h"
#include <QMessageBox>
#include <QInputDialog>
#include <QFont>

DeviceManageDialog::DeviceManageDialog(DeviceManager *manager, QWidget *parent)
    : QDialog(parent), m_manager(manager)
{
    setWindowTitle("设备管理");
    setMinimumSize(560, 420);
    resize(580, 440);
    setStyleSheet(
        "QDialog { background: #f7fff4; }"
        "QLabel { color: #1f5e36; }"
        "QLineEdit, QSpinBox {"
        "  background: #ffffff; color: #1f5e36;"
        "  border: 1px solid #c7f1d4; border-radius: 8px;"
        "  padding: 8px 10px;"
        "  font-size: 14px;"
        "}"
        "QLineEdit:focus, QSpinBox:focus {"
        "  border: 1.5px solid #3dc57a; background: #f4fff8;"
        "}"
        "QListWidget {"
        "  background: #f5fff6; color: #1f5e36;"
        "  border: 1px solid #c7f1d4; border-radius: 10px;"
        "  padding: 4px;"
        "  font-size: 12px;"
        "}"
        "QListWidget::item {"
        "  padding: 8px 10px; border-bottom: 1px solid #daf7e1;"
        "  border-radius: 6px;"
        "}"
        "QListWidget::item:selected {"
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, "
        "    stop:0 #9ff4c1, stop:1 #75e1a0); color: #ffffff;"
        "}"
        "QListWidget::item:hover:!selected {"
        "  background: #e6fff0;"
        "}"
        "QScrollBar:vertical {"
        "  background: transparent; width: 8px; border-radius: 4px;"
        "}"
        "QScrollBar::handle:vertical {"
        "  background: #8de8b2; border-radius: 4px; min-height: 20px;"
        "}"
        "QScrollBar::handle:vertical:hover { background: #6bda97; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"
    );

    auto *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(16);

    // ── 左侧：设备列表 ──
    auto *leftPanel = new QWidget(this);
    auto *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(8);

    auto *listTitle = new QLabel("📡  已保存的设备列表", leftPanel);
    listTitle->setStyleSheet("color:#1f5e36; font-size:12px; font-weight:bold; letter-spacing:1px;");
    leftLayout->addWidget(listTitle);

    m_listWidget = new QListWidget(leftPanel);
    leftLayout->addWidget(m_listWidget, 1);

    // 列表下方快捷操作
    auto *listBtnRow = new QHBoxLayout();
    listBtnRow->setSpacing(6);
    m_upBtn = new QPushButton("↑ 上移", leftPanel);
    m_downBtn = new QPushButton("↓ 下移", leftPanel);
    m_deleteBtn = new QPushButton("✕ 删除", leftPanel);
    for (auto *btn : {m_upBtn, m_downBtn, m_deleteBtn}) {
        btn->setFixedHeight(30);
        btn->setStyleSheet(
            "QPushButton {"
            "  background: #e6fff0; color: #1f5e36; border: none; border-radius: 6px;"
            "  font-size: 11px; font-weight: bold;"
            "}"
            "QPushButton:hover { background: #c7f4d0; color: #124727; }"
            "QPushButton:disabled { background: #f2fff7; color: #92b89a; }"
        );
    }
    listBtnRow->addWidget(m_upBtn);
    listBtnRow->addWidget(m_downBtn);
    listBtnRow->addStretch();
    listBtnRow->addWidget(m_deleteBtn);
    leftLayout->addLayout(listBtnRow);

    mainLayout->addWidget(leftPanel, 1);

    // ── 右侧：编辑面板 ──
    auto *rightPanel = new QWidget(this);
    auto *rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(12);

    auto *editTitle = new QLabel("✏️  设备信息", rightPanel);
    editTitle->setStyleSheet("color:#1f5e36; font-size:12px; font-weight:bold; letter-spacing:1px;");
    rightLayout->addWidget(editTitle);

    // 名称
    auto *nameLabel = new QLabel("设备名称", rightPanel);
    nameLabel->setStyleSheet("color:#a78bfa; font-size:11px;");
    m_nameEdit = new QLineEdit(rightPanel);
    m_nameEdit->setPlaceholderText("例：客厅ESP32");
    rightLayout->addWidget(nameLabel);
    rightLayout->addWidget(m_nameEdit);

    // IP
    auto *ipLabel = new QLabel("设备 IP", rightPanel);
    ipLabel->setStyleSheet("color:#a78bfa; font-size:11px;");
    m_ipEdit = new QLineEdit(rightPanel);
    m_ipEdit->setPlaceholderText("例：192.168.4.1");
    rightLayout->addWidget(ipLabel);
    rightLayout->addWidget(m_ipEdit);

    // 端口
    auto *portLabel = new QLabel("端口号", rightPanel);
    portLabel->setStyleSheet("color:#a78bfa; font-size:11px;");
    m_portSpin = new QSpinBox(rightPanel);
    m_portSpin->setRange(1, 65535);
    m_portSpin->setValue(333);
    rightLayout->addWidget(portLabel);
    rightLayout->addWidget(m_portSpin);

    rightLayout->addStretch();

    // 按钮
    m_addBtn = new QPushButton("＋ 添加新设备", rightPanel);
    m_editBtn = new QPushButton("✎ 保存修改", rightPanel);
    m_editBtn->setEnabled(false);
    for (auto *btn : {m_addBtn, m_editBtn}) {
        btn->setFixedHeight(36);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setStyleSheet(
            "QPushButton {"
            "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, "
            "    stop:0 #9ff4c1, stop:1 #5fdc8f);"
            "  color: #1f5e36; border: none; border-radius: 8px;"
            "  font-weight: bold; letter-spacing: 1px;"
            "}"
            "QPushButton:hover {"
            "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, "
            "    stop:0 #b1f8d1, stop:1 #79e6a2);"
            "}"
            "QPushButton:pressed {"
            "  background: qlineargradient(x1:0, y1:0, x2:1, y2:0, "
            "    stop:0 #7ddaa3, stop:1 #4cb778);"
            "}"
            "QPushButton:disabled { background: #e8fff3; color: #8ab89a; }"
        );
    }
    rightLayout->addWidget(m_addBtn);
    rightLayout->addWidget(m_editBtn);

    mainLayout->addWidget(rightPanel, 1);

    // ── 信号连接 ──
    connect(m_listWidget, &QListWidget::currentRowChanged,
            this, &DeviceManageDialog::onSelectionChanged);
    connect(m_addBtn,    &QPushButton::clicked, this, &DeviceManageDialog::onAddDevice);
    connect(m_editBtn,   &QPushButton::clicked, this, &DeviceManageDialog::onEditDevice);
    connect(m_deleteBtn, &QPushButton::clicked, this, &DeviceManageDialog::onDeleteDevice);
    connect(m_upBtn,     &QPushButton::clicked, this, &DeviceManageDialog::onMoveUp);
    connect(m_downBtn,   &QPushButton::clicked, this, &DeviceManageDialog::onMoveDown);

    // 初始加载
    refreshList();
}

void DeviceManageDialog::refreshList()
{
    m_listWidget->clear();
    for (int i = 0; i < m_manager->count(); i++) {
        DeviceConfig cfg = m_manager->deviceAt(i);
        QString itemText = QString("%1\n    %2:%3")
                               .arg(cfg.name)
                               .arg(cfg.ip)
                               .arg(cfg.port);
        m_listWidget->addItem(itemText);
    }
    onSelectionChanged();
}

int DeviceManageDialog::selectedDeviceIndex()
{
    return m_listWidget->currentRow();
}

void DeviceManageDialog::onSelectionChanged()
{
    int idx = selectedDeviceIndex();
    bool hasSelection = (idx >= 0 && idx < m_manager->count());
    m_editBtn->setEnabled(hasSelection);
    m_deleteBtn->setEnabled(hasSelection);
    m_upBtn->setEnabled(idx > 0);
    m_downBtn->setEnabled(idx >= 0 && idx < m_manager->count() - 1);

    if (hasSelection) {
        DeviceConfig cfg = m_manager->deviceAt(idx);
        m_nameEdit->setText(cfg.name);
        m_ipEdit->setText(cfg.ip);
        m_portSpin->setValue(cfg.port);
    }
}

void DeviceManageDialog::onAddDevice()
{
    QString name = m_nameEdit->text().trimmed();
    QString ip   = m_ipEdit->text().trimmed();
    quint16 port = (quint16)m_portSpin->value();

    if (name.isEmpty() || ip.isEmpty()) {
        QMessageBox::warning(this, "提示", "请填写设备名称和 IP 地址！");
        return;
    }

    DeviceConfig cfg;
    cfg.name = name;
    cfg.ip   = ip;
    cfg.port = port;
    m_manager->addDevice(cfg);
    refreshList();

    // 选中新添加的
    m_listWidget->setCurrentRow(m_manager->count() - 1);
}

void DeviceManageDialog::onEditDevice()
{
    int idx = selectedDeviceIndex();
    if (idx < 0) return;

    QString name = m_nameEdit->text().trimmed();
    QString ip   = m_ipEdit->text().trimmed();
    quint16 port = (quint16)m_portSpin->value();

    if (name.isEmpty() || ip.isEmpty()) {
        QMessageBox::warning(this, "提示", "请填写设备名称和 IP 地址！");
        return;
    }

    DeviceConfig cfg;
    cfg.name = name;
    cfg.ip   = ip;
    cfg.port = port;
    m_manager->updateDevice(idx, cfg);
    refreshList();
    m_listWidget->setCurrentRow(idx);
}

void DeviceManageDialog::onDeleteDevice()
{
    int idx = selectedDeviceIndex();
    if (idx < 0) return;

    DeviceConfig cfg = m_manager->deviceAt(idx);
    auto ret = QMessageBox::question(this, "确认删除",
        QString("确定要删除设备「%1」吗？").arg(cfg.name),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (ret == QMessageBox::Yes) {
        m_manager->removeDevice(idx);
        refreshList();
    }
}

void DeviceManageDialog::onMoveUp()
{
    int idx = selectedDeviceIndex();
    m_manager->moveUp(idx);
    refreshList();
    m_listWidget->setCurrentRow(idx - 1);
}

void DeviceManageDialog::onMoveDown()
{
    int idx = selectedDeviceIndex();
    m_manager->moveDown(idx);
    refreshList();
    m_listWidget->setCurrentRow(idx + 1);
}
