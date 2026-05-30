#include "sensorwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFont>
#include <QFrame>
#include <QScrollArea>

// ─── GaugeCard ────────────────────────────────────────────────
GaugeCard::GaugeCard(const QString &title,
                     const QString &unit,
                     const QString &icon,
                     const QString &color,
                     QWidget *parent)
    : QWidget(parent), m_unit(unit), m_baseColor(color),
      m_currentValue(0.0f), m_minValue(0.0f), m_maxValue(100.0f)
{
    setMinimumSize(170, 158);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(6);

    // 图标行
    m_iconLabel = new QLabel(icon, this);
    QFont iFont = m_iconLabel->font();
    iFont.setPointSize(22);
    m_iconLabel->setFont(iFont);
    m_iconLabel->setAlignment(Qt::AlignCenter);

    // 柱状条容器
    m_barFrame = new QFrame(this);
    m_barFrame->setFixedHeight(20);
    m_barFrame->setStyleSheet(
        "QFrame {"
        "  background: #2d2b55;"
        "  border-radius: 6px;"
        "}"
    );

    auto *barLayout = new QHBoxLayout(m_barFrame);
    barLayout->setContentsMargins(3, 3, 3, 3);
    barLayout->setSpacing(0);

    // 柱状条填充
    m_barFill = new QFrame(m_barFrame);
    m_barFill->setStyleSheet(QString(
        "QFrame {"
        "  background: %1;"
        "  border-radius: 4px;"
        "}"
    ).arg(color));
    m_barFill->setFixedWidth(0);  // 初始宽度为0

    barLayout->addWidget(m_barFill);
    barLayout->addStretch();

    // 数值 + 单位
    m_valueLabel = new QLabel("--", this);
    QFont vFont = m_valueLabel->font();
    vFont.setPointSize(18);
    vFont.setBold(true);
    vFont.setFamily("Consolas");
    m_valueLabel->setFont(vFont);
    m_valueLabel->setAlignment(Qt::AlignCenter);
    m_valueLabel->setStyleSheet(QString("color:%1;").arg(color));

    // 标题 + 单位
    m_titleLabel = new QLabel(QString("%1  [%2]").arg(title, unit), this);
    QFont tFont = m_titleLabel->font();
    tFont.setPointSize(9);
    m_titleLabel->setFont(tFont);
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setStyleSheet("color: #64748b; padding-bottom: 2px;");

    root->addWidget(m_iconLabel);
    root->addWidget(m_barFrame);
    root->addWidget(m_valueLabel);
    root->addWidget(m_titleLabel);

    setStyleSheet(
        "GaugeCard {"
        "  background: #1a1a2e;"
        "  border-radius: 12px;"
        "  border: 1px solid #2d2b55;"
        "}"
    );
}

void GaugeCard::setRange(float minVal, float maxVal)
{
    m_minValue = minVal;
    m_maxValue = maxVal;
    updateBar();
}

void GaugeCard::updateBar()
{
    // 计算百分比
    float range = m_maxValue - m_minValue;
    if (range <= 0) range = 1.0f;
    
    float percentage = (m_currentValue - m_minValue) / range;
    percentage = qBound(0.0f, percentage, 1.0f);
    
    // 计算填充宽度
    int frameWidth = m_barFrame->width() - 6;  // 减去边距
    int fillWidth = (int)(frameWidth * percentage);
    m_barFill->setFixedWidth(qMax(fillWidth, 4));  // 最小宽度为4像素
}

void GaugeCard::setValue(float v)
{
    m_currentValue = v;
    
    // 根据数值范围调整显示精度
    if (qAbs(v) >= 1000) {
        m_valueLabel->setText(QString::number((double)v, 'f', 0));
    } else if (qAbs(v) >= 100) {
        m_valueLabel->setText(QString::number((double)v, 'f', 1));
    } else {
        m_valueLabel->setText(QString::number((double)v, 'f', 1));
    }
    
    updateBar();
}

void GaugeCard::setAlarm(bool alarm)
{
    QString color = alarm ? "#f87171" : m_baseColor;
    m_valueLabel->setStyleSheet(QString("color:%1;").arg(color));
    m_barFill->setStyleSheet(QString(
        "QFrame {"
        "  background: %1;"
        "  border-radius: 4px;"
        "}"
    ).arg(color));
    
    if (alarm) {
        setStyleSheet(
            "GaugeCard {"
            "  background: #2a1a1a;"
            "  border-radius: 12px;"
            "  border: 1.5px solid #f87171;"
            "}"
        );
    } else {
        setStyleSheet(
            "GaugeCard {"
            "  background: #1a1a2e;"
            "  border-radius: 12px;"
            "  border: 1px solid #2d2b55;"
            "}"
        );
    }
}

// ─── SensorWidget ─────────────────────────────────────────────
SensorWidget::SensorWidget(QWidget *parent) : QWidget(parent)
{
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(8, 8, 8, 8);
    rootLayout->setSpacing(0);
    rootLayout->setAlignment(Qt::AlignTop);

    auto *scrollArea = new QScrollArea(this);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setWidgetResizable(true);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea->setAlignment(Qt::AlignHCenter | Qt::AlignTop);
    scrollArea->setStyleSheet(
        "QScrollArea { background: transparent; border: none; }"
        "QScrollBar:vertical { background: transparent; width: 8px; margin: 4px 0px 4px 0px; }"
        "QScrollBar::handle:vertical { background: #c8ecd5; border-radius: 4px; }"
        "QScrollBar::handle:vertical:hover { background: #2ecc71; }"
        "QScrollBar::add-line, QScrollBar::sub-line { height: 0px; }"
    );
    scrollArea->viewport()->setStyleSheet("background: transparent;");

    auto *content = new QWidget;
    content->setStyleSheet("background: transparent;");
    content->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    auto *layout = new QGridLayout(content);
    layout->setSpacing(12);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setColumnStretch(0, 1);
    layout->setColumnStretch(1, 1);
    layout->setColumnStretch(2, 1);

    // 配色：温暖橙 / 天蓝 / 翠绿 / 紫色 / 红橙(可燃气体) / 金黄(光照)
    m_tempCard  = new GaugeCard("温度",     "°C",    "🌡",  "#fb923c", content);
    m_humiCard  = new GaugeCard("湿度",     "%RH",   "💧",  "#38bdf8", content);
    m_pressCard = new GaugeCard("大气压",   "hPa",   "🌐",  "#34d399", content);
    m_co2Card   = new GaugeCard("CO₂浓度",  "ppm",   "🌿",  "#a78bfa", content);
    m_gasCard   = new GaugeCard("可燃气体", "ppm",   "🔥",  "#f97316", content);
    m_lightCard = new GaugeCard("光照强度", "Lux",   "☀",   "#facc15", content);

    // 设置每个传感器的量程范围，以便柱状图正确显示百分比
    m_tempCard->setRange(-10.0f, 60.0f);      // 温度：-10 ~ 60°C
    m_humiCard->setRange(0.0f, 100.0f);       // 湿度：0 ~ 100%RH
    m_pressCard->setRange(980.0f, 1050.0f);  // 气压：980 ~ 1050 hPa
    m_co2Card->setRange(0.0f, 2000.0f);      // CO2：0 ~ 2000 ppm
    m_gasCard->setRange(0.0f, 1000.0f);       // 气体：0 ~ 1000 ppm
    m_lightCard->setRange(0.0f, 10000.0f);   // 光照：0 ~ 10000 Lux

    // 3列×2行布局
    layout->addWidget(m_tempCard,  0, 0);
    layout->addWidget(m_humiCard,  0, 1);
    layout->addWidget(m_pressCard, 0, 2);
    layout->addWidget(m_co2Card,   1, 0);
    layout->addWidget(m_gasCard,   1, 1);
    layout->addWidget(m_lightCard, 1, 2);

    scrollArea->setWidget(content);
    rootLayout->addWidget(scrollArea);
}

void SensorWidget::updateData(const SensorData &data)
{
    m_tempCard->setValue(data.temperature);
    m_humiCard->setValue(data.humidity);
    m_pressCard->setValue(data.pressure);
    m_co2Card->setValue(data.co2);
    m_gasCard->setValue(data.gas);
    m_lightCard->setValue(data.light);

    // 告警阈值
    m_tempCard->setAlarm(data.temperature > 45.0f);
    m_humiCard->setAlarm(data.humidity > 90.0f || data.humidity < 20.0f);
    m_co2Card->setAlarm(data.co2 > 1000.0f);
    m_gasCard->setAlarm(data.gas > 500.0f);        // 可燃气体 > 500 ppm 报警
    m_lightCard->setAlarm(data.light > 10000.0f);  // 光照 > 10000 Lux 报警（强光）
}
