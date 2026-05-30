#include "controlwidget.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFont>
#include <QSizePolicy>

// ─── DeviceButton ─────────────────────────────────────────────
DeviceButton::DeviceButton(const QString &label, const QString &icon, QWidget *parent)
    : QPushButton("", parent), m_label(label)
{
    setCheckable(false);
    setMinimumSize(100, 60);
    setMaximumHeight(70);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    // 初始化文字
    setText(icon + "\n" + label + "\n○ OFF");
    refresh();

    connect(this, &QPushButton::clicked, this, [this]() {
        m_on = !m_on;
        refresh();
        emit toggled(m_on);
    });
}

void DeviceButton::setState(bool on)
{
    m_on = on;
    refresh();
}

void DeviceButton::refresh()
{
    // 提取图标和标签（格式: "emoji\nlabel\n● ON"）
    QStringList parts = text().split('\n');
    QString icon = parts.size() >= 1 ? parts[0] : "";
    QString label = parts.size() >= 2 ? parts[1] : m_label;
    if (icon.isEmpty()) icon = "⚙";

    if (m_on) {
        setStyleSheet(
            "QPushButton {"
            "  background: #bbf7d0;"
            "  color: #065f46;"
            "  border-radius: 14px;"
            "  border: 2px solid #16a34a;"
            "  font-weight: bold;"
            "  font-size: 10px;"
            "  min-height: 60px;"
            "  max-height: 70px;"
            "  padding: 4px 8px;"
            "  text-align: center;"
            "  line-height: 16px;"
            "}"
            "QPushButton:hover {"
            "  background: #86efac;"
            "  border: 2px solid #0f766e;"
            "}"
            "QPushButton:pressed {"
            "  background: #4ade80;"
            "}"
        );
        setText(icon + "\n" + label + "\n● ON");
    } else {
        setStyleSheet(
            "QPushButton {"
            "  background: #ecfdf5;"
            "  color: #134e4a;"
            "  border-radius: 14px;"
            "  border: 1.5px solid #4ade80;"
            "  font-weight: bold;"
            "  font-size: 10px;"
            "  min-height: 60px;"
            "  max-height: 70px;"
            "  padding: 4px 8px;"
            "  text-align: center;"
            "  line-height: 16px;"
            "}"
            "QPushButton:hover {"
            "  background: #dcfce7;"
            "  color: #0f5132;"
            "  border: 1.5px solid #22c55e;"
            "}"
            "QPushButton:pressed {"
            "  background: #bbf7d0;"
            "}"
        );
        setText(icon + "\n" + label + "\n○ OFF");
    }
}

// ─── ControlWidget ────────────────────────────────────────────
ControlWidget::ControlWidget(QWidget *parent) : QWidget(parent)
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(1);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    // LED 区域
    auto *ledWidget = new QWidget(this);
    auto *ledLayout = new QHBoxLayout(ledWidget);
    ledLayout->setSpacing(1);
    ledLayout->setContentsMargins(4, 4, 4, 4);
    for (int i = 0; i < 2; i++) {
        m_led[i] = new DeviceButton(QString("LED %1").arg(i + 1), "💡", ledWidget);
        m_led[i]->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::MinimumExpanding);
        ledLayout->addWidget(m_led[i], 1);

        int idx = i;
        connect(m_led[i], &DeviceButton::toggled, this, [this, idx](bool on){
            emit ledChanged(idx + 1, on);
        });
    }
    ledLayout->setStretch(0, 1);
    ledLayout->setStretch(1, 1);
    mainLayout->addWidget(makeGroup("💡  LED 控制", ledWidget));

    // 继电器区域（吸烟机 / 空调 / 饮水机 / 窗户）
    auto *relayWidget = new QWidget(this);
    auto *relayLayout = new QHBoxLayout(relayWidget);
    relayLayout->setSpacing(1);
    relayLayout->setContentsMargins(4, 4, 4, 4);

    // 继电器设备名称和图标
    struct RelayInfo {
        QString name;
        QString icon;
    };
    RelayInfo relayInfos[4] = {
        {"吸烟机", "🚬"},
        {"空调", "❄"},
        {"饮水机", "🥤"},
        {"窗户", "🪟"}
    };

    for (int i = 0; i < 4; i++) {
        m_relay[i] = new DeviceButton(relayInfos[i].name, relayInfos[i].icon, relayWidget);
        m_relay[i]->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::MinimumExpanding);
        relayLayout->addWidget(m_relay[i], 1);

        int idx = i;
        connect(m_relay[i], &DeviceButton::toggled, this, [this, idx](bool on){
            emit relayChanged(idx + 1, on);
        });
    }
    relayLayout->setStretch(0, 1);
    relayLayout->setStretch(1, 1);
    relayLayout->setStretch(2, 1);
    relayLayout->setStretch(3, 1);
    mainLayout->addWidget(makeGroup("🔌  继电器控制", relayWidget));

    // 蜂鸣器区域
    auto *buzWidget = new QWidget(this);
    auto *buzLayout = new QHBoxLayout(buzWidget);
    buzLayout->setSpacing(1);
    buzLayout->setContentsMargins(4, 4, 4, 4);
    m_buzzer = new DeviceButton("蜂鸣器", "🔔", buzWidget);
    m_buzzer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::MinimumExpanding);
    buzLayout->addWidget(m_buzzer, 1);
    connect(m_buzzer, &DeviceButton::toggled, this, &ControlWidget::buzzerChanged);
    mainLayout->addWidget(makeGroup("🔔  蜂鸣器控制", buzWidget));

    mainLayout->addStretch();
}

void ControlWidget::syncState(const SensorData &data)
{
    for (int i = 0; i < 2; i++) {
        bool was = m_led[i]->state();
        if (was != data.led[i]) {
            m_led[i]->setState(data.led[i]);
        }
    }
    for (int i = 0; i < 4; i++) {
        bool was = m_relay[i]->state();
        if (was != data.relay[i]) {
            m_relay[i]->setState(data.relay[i]);
        }
    }
    bool wasBuz = m_buzzer->state();
    if (wasBuz != data.buzzer) {
        m_buzzer->setState(data.buzzer);
    }
}

void ControlWidget::resetState()
{
    for (int i = 0; i < 2; i++) {
        m_led[i]->setState(false);
    }
    for (int i = 0; i < 4; i++) {
        m_relay[i]->setState(false);
    }
    m_buzzer->setState(false);
    emit ledChanged(1, false);
    emit ledChanged(2, false);
    emit relayChanged(1, false);
    emit relayChanged(2, false);
    emit relayChanged(3, false);
    emit relayChanged(4, false);
    emit buzzerChanged(false);
}

QGroupBox *ControlWidget::makeGroup(const QString &title, QWidget *content)
{
    auto *gb = new QGroupBox(title, this);
    gb->setStyleSheet(
        "QGroupBox {"
        "  background: #f8fffb;"
        "  border-radius: 16px;"
        "  border: 1px solid #bbf7d0;"
        "  margin-top: 16px;"
        "  padding-top: 8px;"
        "  color: #134e4a;"
        "  font-size: 12px;"
        "  font-weight: bold;"
        "}"
        "QGroupBox::title {"
        "  subcontrol-origin: margin;"
        "  left: 16px;"
        "  padding: 0 8px;"
        "  color: #16a34a;"
        "}"
    );
    auto *lay = new QVBoxLayout(gb);
    lay->setContentsMargins(4, 4, 4, 4);
    lay->setSpacing(0);
    lay->addStretch(1);
    lay->addWidget(content);
    lay->addStretch(1);
    return gb;
}
