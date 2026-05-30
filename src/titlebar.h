#pragma once
#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include <QHBoxLayout>
#include <QTimer>
#include <QDateTime>

class TitleBar : public QWidget
{
    Q_OBJECT
public:
    explicit TitleBar(QWidget *parent = nullptr);

    // 供父窗口调用，处理鼠标事件转发
    void setButtonsEnabled(bool enabled);

signals:
    void minimizeClicked();
    void maximizeClicked();
    void closeClicked();

protected:
    // 标题栏自身响应双击最大化
    void mouseDoubleClickEvent(QMouseEvent *event);

private:
    QPushButton *createBtn(const QString &text, const QString &normalColor,
                           const QString &hoverColor, const QString &hoverBg,
                           const QString &pressBg);

    QLabel      *m_iconLabel;
    QLabel      *m_titleLabel;
    QLabel      *m_timeLabel;
    QPushButton *m_minBtn;
    QPushButton *m_maxBtn;
    QPushButton *m_closeBtn;
};
