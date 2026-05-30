#pragma once
#include <QWidget>
#include <QLabel>
#include <QGroupBox>
#include <QGridLayout>
#include <QFrame>
#include "deviceprotocol.h"

// 单个仪表盘卡片：图标 + 柱状图 + 数值 + 单位 + 标题
class GaugeCard : public QWidget
{
    Q_OBJECT
public:
    explicit GaugeCard(const QString &title,
                       const QString &unit,
                       const QString &icon,
                       const QString &color,
                       QWidget *parent = nullptr);
    void setValue(float v);
    void setRange(float minVal, float maxVal);
    void setAlarm(bool alarm);

private:
    void updateBar();

    QLabel *m_valueLabel;
    QLabel *m_titleLabel;
    QLabel *m_iconLabel;
    QFrame *m_barFrame;
    QFrame *m_barFill;
    QString m_unit;
    QString m_baseColor;
    float m_currentValue;
    float m_minValue;
    float m_maxValue;
};

// 传感器监控面板（温度、湿度、压力、CO₂、可燃气体、光照）
class SensorWidget : public QWidget
{
    Q_OBJECT
public:
    explicit SensorWidget(QWidget *parent = nullptr);
    void updateData(const SensorData &data);

private:
    GaugeCard *m_tempCard;
    GaugeCard *m_humiCard;
    GaugeCard *m_pressCard;
    GaugeCard *m_co2Card;
    GaugeCard *m_gasCard;
    GaugeCard *m_lightCard;
};
