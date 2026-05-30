#include "titlebar.h"
#include <QApplication>
#include <QFont>
#include <QPixmap>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFrame>

TitleBar::TitleBar(QWidget *parent) : QWidget(parent)
{
    setFixedHeight(48);

    // 外层纵向布局：顶部按钮行 + 底部细线
    auto *outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);
    outerLayout->setSpacing(0);

    // 内容行
    auto *contentRow = new QWidget(this);
    contentRow->setStyleSheet(
        "background: qlineargradient(x1:0, y1:0, x2:1, y2:0, "
        "stop:0 #e8f8f0, stop:1 #d4edd9);"
    );
    auto *layout = new QHBoxLayout(contentRow);
    layout->setContentsMargins(14, 0, 4, 0);
    layout->setSpacing(0);

    // ── 左侧：图标 + 标题 ──
    m_iconLabel = new QLabel(this);
    m_iconLabel->setFixedSize(26, 26);
    QPixmap iconPixmap(":/appicon.svg");
    if (!iconPixmap.isNull()) {
        m_iconLabel->setPixmap(iconPixmap.scaled(26, 26, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        m_iconLabel->setText("📡");
        m_iconLabel->setStyleSheet("font-size:16px; background:transparent;");
    }

    m_titleLabel = new QLabel("智能监控", this);
    QFont tf = m_titleLabel->font();
    tf.setPointSize(11);
    tf.setBold(true);
    m_titleLabel->setFont(tf);
    m_titleLabel->setStyleSheet(
        "color: qlineargradient(x1:0, y1:0, x2:1, y2:0, "
        "stop:0 #1a3c2a, stop:0.5 #2d6a4f, stop:1 #27ae60); "
        "background:transparent; letter-spacing: 1px;"
    );

    auto *verLabel = new QLabel("v2.0", this);
    verLabel->setStyleSheet("color:#5a9a78; font-size:15px; background:transparent; padding-left:6px;");

    layout->addWidget(m_iconLabel);
    layout->addSpacing(8);
    layout->addWidget(m_titleLabel);
    layout->addWidget(verLabel);
    layout->addStretch();

    // ── 时钟 ──
    m_timeLabel = new QLabel(this);
    m_timeLabel->setStyleSheet(
        "color:#5a9a78; font-size:15px; background:transparent; "
        "padding-right:10px; font-family:'Consolas','Courier New';"
    );
    auto *clockTimer = new QTimer(this);
    clockTimer->setInterval(1000);
    connect(clockTimer, &QTimer::timeout, this, [this]() {
        m_timeLabel->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd  hh:mm:ss"));
    });
    clockTimer->start();
    layout->addWidget(m_timeLabel);

    // ── 右侧：按钮组 ──
    m_minBtn = createBtn("─",  "#5a9a78", "#1a3c2a", "#c8ecd5", "#a8d8ba");
    m_maxBtn = createBtn("□",  "#5a9a78", "#1a3c2a", "#c8ecd5", "#a8d8ba");
    m_closeBtn = createBtn("✕", "#5a9a78", "#ffffff", "#e74c3c", "#c0392b");
    m_closeBtn->setStyleSheet(
        "QPushButton {"
        "  background: transparent; color: #5a9a78; border: none;"
        "  font-size: 15px; font-weight: bold;"
        "}"
        "QPushButton:hover { background: #e74c3c; color: #fff; }"
        "QPushButton:pressed { background: #c0392b; color: #fff; }"
    );

    layout->addWidget(m_minBtn);
    layout->addWidget(m_maxBtn);
    layout->addWidget(m_closeBtn);

    // 底部装饰线
    auto *line = new QFrame(this);
    line->setFrameShape(QFrame::HLine);
    line->setFixedHeight(1);
    line->setStyleSheet(
        "background: qlineargradient(x1:0, y1:0, x2:1, y2:0, "
        "stop:0 #2ecc71, stop:0.5 #27ae60, stop:1 #2ecc71);"
    );

    outerLayout->addWidget(contentRow, 1);
    outerLayout->addWidget(line);

    // ── 信号连接 ──
    connect(m_minBtn,  &QPushButton::clicked, this, &TitleBar::minimizeClicked);
    connect(m_maxBtn,  &QPushButton::clicked, this, &TitleBar::maximizeClicked);
    connect(m_closeBtn, &QPushButton::clicked, this, &TitleBar::closeClicked);
}

QPushButton *TitleBar::createBtn(const QString &text,
                                  const QString &normalColor,
                                  const QString &hoverColor,
                                  const QString &hoverBg,
                                  const QString &pressBg)
{
    auto *btn = new QPushButton(text, this);
    btn->setFixedSize(40, 40);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setStyleSheet(QString(
        "QPushButton {"
        "  background: transparent; color: %1; border: none;"
        "  font-size: 15px; font-weight: bold;"
        "}"
        "QPushButton:hover { background: %2; color: %3; }"
        "QPushButton:pressed { background: %4; color: %3; }"
    ).arg(normalColor, hoverBg, hoverColor, pressBg));
    return btn;
}

void TitleBar::setButtonsEnabled(bool enabled)
{
    m_minBtn->setEnabled(enabled);
    m_maxBtn->setEnabled(enabled);
    m_closeBtn->setEnabled(enabled);
}

void TitleBar::mouseDoubleClickEvent(QMouseEvent *event)
{
    Q_UNUSED(event)
    emit maximizeClicked();
}
