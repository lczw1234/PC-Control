#pragma once
#include <QWidget>
#include <QTextEdit>
#include <QLabel>
#include <QScrollBar>

class LogWidget : public QWidget
{
    Q_OBJECT
public:
    explicit LogWidget(QWidget *parent = nullptr);

    void appendLog(const QString &msg, const QString &level = "info");
    void appendTx(const QByteArray &data);
    void appendRx(const QByteArray &data);
    void clear();

private:
    QTextEdit *m_edit;
};
