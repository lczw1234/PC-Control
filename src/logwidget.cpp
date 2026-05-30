#include "logwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QDateTime>
#include <QScrollBar>
#include <QFont>

LogWidget::LogWidget(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);

    // 标题栏
    auto *bar = new QWidget(this);
    auto *barLayout = new QHBoxLayout(bar);
    barLayout->setContentsMargins(4, 2, 4, 2);
    auto *title = new QLabel("📋  通信日志", bar);
    title->setStyleSheet("color:#166534; font-size:12px; font-weight:bold; letter-spacing:1px;");
    auto *clearBtn = new QPushButton("清空", bar);
    clearBtn->setFixedSize(52, 24);
    clearBtn->setStyleSheet(
        "QPushButton{background:#f0fdf4;color:#14532d;border-radius:6px;font-size:11px;border:1px solid #86efac;}"
        "QPushButton:hover{background:#dcfce7;color:#14532d;}"
    );
    barLayout->addWidget(title);
    barLayout->addStretch();
    barLayout->addWidget(clearBtn);
    layout->addWidget(bar);

    m_edit = new QTextEdit(this);
    m_edit->setReadOnly(true);
    m_edit->setFont(QFont("Consolas", 11));
    m_edit->setStyleSheet(
        "QTextEdit {"
        "  background: #ffffff;"
        "  color: #0f172a;"
        "  border: 1px solid #bbf7d0;"
        "  border-radius: 10px;"
        "  padding: 10px;"
        "  font-size: 11px;"
        "}"
        "QScrollBar:vertical {"
        "  background: #ffffff; width: 8px; border-radius:4px;"
        "}"
        "QScrollBar::handle:vertical {"
        "  background: #4ade80; border-radius:4px; min-height: 20px;"
        "}"
        "QScrollBar::handle:vertical:hover { background: #22c55e; }"
    );
    layout->addWidget(m_edit);

    connect(clearBtn, &QPushButton::clicked, this, &LogWidget::clear);
}

void LogWidget::appendLog(const QString &msg, const QString &level)
{
    QString color = "#14532d";
    QString prefix = "[INFO]";
    if (level == "error") { color = "#dc2626"; prefix = "[ERR ]"; }
    else if (level == "warn")  { color = "#b45309"; prefix = "[WARN]"; }
    else if (level == "ok")    { color = "#16a34a"; prefix = "[ OK ]"; }
    else if (level == "tx")    { color = "#0ea5e9"; prefix = "[ TX ]"; }
    else if (level == "rx")    { color = "#7c3aed"; prefix = "[ RX ]"; }

    QString time = QDateTime::currentDateTime().toString("hh:mm:ss.zzz");
    QString html = QString("<span style='color:#334155;font-weight:bold;'>%1</span> "
                           "<span style='color:%2;font-weight:bold;'>%3</span> "
                           "<span style='color:#0f172a;'>%4</span>")
                       .arg(time, color, prefix, msg.toHtmlEscaped());
    m_edit->append(html);
    // 自动滚到底部
    m_edit->verticalScrollBar()->setValue(m_edit->verticalScrollBar()->maximum());
}

void LogWidget::appendTx(const QByteArray &data)
{
    appendLog(QString::fromUtf8(data).trimmed(), "tx");
}

void LogWidget::appendRx(const QByteArray &data)
{
    appendLog(QString::fromUtf8(data).trimmed(), "rx");
}

void LogWidget::clear()
{
    m_edit->clear();
}
