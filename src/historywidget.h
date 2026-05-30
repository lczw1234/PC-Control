#pragma once
#include <QWidget>
#include <QChartView>
#include <QChart>
#include <QLineSeries>
#include <QDateTimeAxis>
#include <QValueAxis>
#include <QComboBox>
#include <QDateTimeEdit>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QVector>
#include <QPair>
#include <QPointF>
#include <QToolTip>
#include <QMouseEvent>
#include <QCursor>
#include <QPainter>
#include <QStandardItemModel>
#include <QListView>
#include <limits>
#include "sensordatamanager.h"

QT_CHARTS_USE_NAMESPACE

// ─────────────────────────────────────────────────────────────
//  自定义 ChartView：支持鼠标悬停显示 tooltip + 十字线
// ─────────────────────────────────────────────────────────────
class ChartView : public QChartView
{
    Q_OBJECT
public:
    explicit ChartView(QWidget *parent = nullptr)
        : QChartView(parent), m_series(nullptr), m_mouseInPlot(false)
    {
        // 设置默认箭头光标，去掉小手
        setCursor(Qt::ArrowCursor);
        // 启用鼠标追踪
        setMouseTracking(true);
    }

    void bindSeries(QLineSeries *series, QDateTimeAxis *, QValueAxis *,
                    const QString &unit, const QString &paramName = QString())
    {
        m_series = series;
        m_unit   = unit;
        m_paramName = paramName;
        // 单条绑定时同步清空多曲线 map
        m_seriesInfoMap.clear();
    }

    // 多曲线绑定：key -> {series, name, unit, color}
    struct SeriesInfo {
        QLineSeries *series;
        QString      name;
        QString      unit;
        QColor       color;
    };
    void bindSeriesMap(const QMap<QString, SeriesInfo> &infoMap)
    {
        m_seriesInfoMap = infoMap;
        // 同时用第一条兼容旧逻辑
        if (!infoMap.isEmpty()) {
            const SeriesInfo &first = infoMap.first();
            m_series    = first.series;
            m_unit      = first.unit;
            m_paramName = first.name;
        }
    }

    // 外部清数据时调用，清除十字线
    void clearCrosshair()
    {
        m_mouseInPlot = false;
        m_mousePos = QPoint();
        m_currentValue.clear();
        m_currentTime.clear();
        viewport()->update();
    }

    // 设置当前数据信息（用于左上角显示）
    void setCurrentData(const QString &paramName, const QString &unit)
    {
        m_paramName = paramName;
        m_unit = unit;
    }

    // 获取当前数据文本
    QString getCurrentDataText() const
    {
        if (m_currentTime.isEmpty() || m_currentValue.isEmpty())
            return QString();
        return QString("%1: %2\nx=%3\ny=%4")
            .arg(m_paramName)
            .arg(m_paramName.contains("温度") ? "系统平均温度" : m_paramName)
            .arg(m_currentTime)
            .arg(m_currentValue);
    }

protected:
    void mouseMoveEvent(QMouseEvent *event) override
    {
        // 保持箭头光标，不显示小手
        setCursor(Qt::ArrowCursor);

        QPoint pos = event->pos();
        QRect plotRect = chart()->plotArea().adjusted(-2, -2, 2, 2).toRect();

        if (plotRect.contains(pos)) {
            m_mouseInPlot = true;
            m_mousePos = pos;
            showTip(pos);
            viewport()->update();  // 触发重绘，画十字线
        } else {
            if (m_mouseInPlot) {
                m_mouseInPlot = false;
                m_mousePos = QPoint();
                viewport()->update();
                QToolTip::hideText();
            }
        }
        QChartView::mouseMoveEvent(event);
    }

    void leaveEvent(QEvent *) override
    {
        if (m_mouseInPlot) {
            m_mouseInPlot = false;
            m_mousePos = QPoint();
            viewport()->update();
            QToolTip::hideText();
        }
    }

    void drawForeground(QPainter *painter, const QRectF &rect) override
    {
        QChartView::drawForeground(painter, rect);

        if (!m_mouseInPlot || !chart() || m_mousePos.isNull())
            return;

        QRectF plotArea = chart()->plotArea();
        if (!plotArea.contains(m_mousePos))
            return;

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);

        // 红色虚线十字线（仿照第二张图的样式）
        QColor lineColor("#e74c3c");      // 红色主线
        lineColor.setAlpha(220);

        // 画红色虚线
        QPen mainPen(lineColor, 1.5, Qt::DashLine);
        mainPen.setDashPattern({8, 4});
        painter->setPen(mainPen);
        painter->drawLine(QPointF(m_mousePos.x(), plotArea.top()),
                          QPointF(m_mousePos.x(), plotArea.bottom()));
        painter->drawLine(QPointF(plotArea.left(),  m_mousePos.y()),
                          QPointF(plotArea.right(), m_mousePos.y()));

        // 交点：红色小圆点
        painter->setPen(Qt::NoPen);
        painter->setBrush(lineColor);
        painter->drawEllipse(m_mousePos, 4, 4);

        // 左上角数据信息面板
        if (!m_currentTime.isEmpty()) {
            QFont font = painter->font();
            font.setPointSize(10);
            font.setFamily("Microsoft YaHei");
            painter->setFont(font);
            QFontMetrics fm(font);
            int lineHeight = fm.height() + 6;
            int padding    = 10;

            // 构建要显示的行列表
            // 第1行：时间
            QStringList lines;
            lines << ("X: " + m_currentTime);

            // 多曲线模式
            if (!m_seriesInfoMap.isEmpty()) {
                for (auto it = m_tooltipValues.begin(); it != m_tooltipValues.end(); ++it) {
                    const SeriesInfo &si = m_seriesInfoMap.value(it.key());
                    lines << QString("Y[%1]: %2 %3")
                                 .arg(si.name)
                                 .arg(it.value())
                                 .arg(si.unit);
                }
            } else {
                // 单曲线兼容模式
                if (!m_currentValue.isEmpty())
                    lines << ("Y: " + m_currentValue + " " + m_unit);
            }

            // 计算面板宽度
            int textWidth = 0;
            for (const QString &l : lines)
                textWidth = qMax(textWidth, fm.horizontalAdvance(l));

            int totalLines = lines.size();
            // 第1行统一显示"传感器数据"
            QString titleLine = QString("传感器数据");
            int titleWidth = fm.horizontalAdvance(titleLine);
            textWidth = qMax(textWidth, titleWidth);

            QRectF infoRect(plotArea.left() + 10, plotArea.top() + 10,
                            textWidth + padding * 2,
                            lineHeight * (totalLines + 1) + padding * 2);  // +1 for title

            painter->setBrush(QBrush(QColor(255, 255, 255, 235)));
            painter->setPen(QPen(QColor("#e74c3c"), 1.5));
            painter->drawRoundedRect(infoRect, 6, 6);

            // 标题行（加粗）
            QFont boldFont = font;
            boldFont.setBold(true);
            painter->setFont(boldFont);
            painter->setPen(QColor("#333333"));
            painter->drawText(QPointF(infoRect.left() + padding,
                                      infoRect.top() + padding + fm.ascent()), titleLine);

            painter->setFont(font);

            // 数据行
            for (int i = 0; i < lines.size(); i++) {
                // 多曲线：Y行用对应颜色标注
                if (!m_seriesInfoMap.isEmpty() && i >= 1) {
                    // 取该行对应的 key（lines[0] 是时间，lines[1..] 是各曲线值）
                    int idx = i - 1;
                    if (idx < m_seriesInfoMap.size()) {
                        QColor c = m_seriesInfoMap.values().at(idx).color;
                        // 画左侧小色块
                        QRectF dot(infoRect.left() + padding - 2,
                                   infoRect.top() + padding + lineHeight * (i + 1) + fm.ascent() / 2 - 4,
                                   8, 8);
                        painter->setBrush(c);
                        painter->setPen(Qt::NoPen);
                        painter->drawEllipse(dot);
                        painter->setPen(QColor("#333333"));
                        painter->drawText(QPointF(infoRect.left() + padding + 12,
                                                  infoRect.top() + padding + lineHeight * (i + 1) + fm.ascent()),
                                          lines[i]);
                        continue;
                    }
                }
                painter->setPen(QColor("#555555"));
                painter->drawText(QPointF(infoRect.left() + padding,
                                          infoRect.top() + padding + lineHeight * (i + 1) + fm.ascent()),
                                  lines[i]);
            }
        }

        painter->restore();
    }

private:
    void showTip(const QPoint &screenPos)
    {
        // 多曲线模式
        if (!m_seriesInfoMap.isEmpty()) {
            QPointF plotPos = chart()->mapToValue(screenPos);

            // 先找所有曲线中 X 方向最近的时间基准
            qint64 closestX = -1;
            double minDist = std::numeric_limits<double>::max();
            for (auto it = m_seriesInfoMap.begin(); it != m_seriesInfoMap.end(); ++it) {
                QLineSeries *s = it.value().series;
                if (!s || s->count() == 0) continue;
                for (const QPointF &pt : s->points()) {
                    double d = qAbs(pt.x() - plotPos.x());
                    if (d < minDist) { minDist = d; closestX = (qint64)pt.x(); }
                }
            }
            if (closestX < 0) {
                m_currentTime.clear();
                m_tooltipValues.clear();
                viewport()->update();
                return;
            }

            // 阈值检查（用第一条曲线估算）
            QLineSeries *firstSeries = m_seriesInfoMap.first().series;
            if (firstSeries && firstSeries->count() > 1) {
                double span = qAbs(firstSeries->at(firstSeries->count()-1).x()
                                   - firstSeries->at(0).x());
                double threshold = span / 40.0;
                if (minDist > threshold) {
                    m_currentTime.clear();
                    m_tooltipValues.clear();
                    viewport()->update();
                    return;
                }
            }

            QDateTime dt = QDateTime::fromMSecsSinceEpoch(closestX);
            m_currentTime = dt.toString("yyyy-MM-dd HH:mm:ss");

            // 为每条曲线找对应时间最近的值
            m_tooltipValues.clear();
            for (auto it = m_seriesInfoMap.begin(); it != m_seriesInfoMap.end(); ++it) {
                QLineSeries *s = it.value().series;
                if (!s || s->count() == 0) continue;
                double bestVal = 0, bestDist = std::numeric_limits<double>::max();
                for (const QPointF &pt : s->points()) {
                    double d = qAbs(pt.x() - (double)closestX);
                    if (d < bestDist) { bestDist = d; bestVal = pt.y(); }
                }
                m_tooltipValues[it.key()] = QString::number(bestVal, 'f', 1);
            }

            QToolTip::hideText();
            return;
        }

        // 单曲线兼容模式
        if (!m_series || m_series->points().isEmpty())
            return;

        const auto &pts = m_series->points();

        // 鼠标坐标映射到逻辑坐标
        QPointF plotPos = chart()->mapToValue(screenPos);

        // 找 x 方向最近的数据点
        QPointF nearest;
        double minDist = std::numeric_limits<double>::max();
        for (const QPointF &pt : pts) {
            double d = qAbs(pt.x() - plotPos.x());
            if (d < minDist) { minDist = d; nearest = pt; }
        }

        // 超过阈值则太远，不提示
        double threshold = (m_series->count() > 1)
            ? qAbs(pts.last().x() - pts.first().x()) / 40.0
            : 1.0;
        if (minDist > threshold) {
            m_currentTime.clear();
            m_currentValue.clear();
            viewport()->update();
            return;
        }

        QDateTime dt = QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(nearest.x()));
        m_currentTime = dt.toString("yyyy-MM-dd HH:mm:ss");
        m_currentValue = QString::number(nearest.y(), 'f', 1);

        // 不再显示 tooltip，信息由左上角面板显示
        QToolTip::hideText();
    }

    QMap<QString, SeriesInfo>  m_seriesInfoMap;   // 多曲线信息
    QMap<QString, QString>     m_tooltipValues;   // key -> 当前值字符串

    QLineSeries *m_series;
    QString      m_unit;
    QString      m_paramName;     // 参数名称（如"温度"、"湿度"）
    QString      m_currentTime;   // 当前时间字符串
    QString      m_currentValue;  // 当前数值字符串
    bool         m_mouseInPlot;
    QPoint       m_mousePos;   // 鼠标在 viewport 中的像素坐标
};

// ─────────────────────────────────────────────────────────────
//  历史数据界面
// ─────────────────────────────────────────────────────────────
class HistoryWidget : public QWidget
{
    Q_OBJECT
public:
    explicit HistoryWidget(SensorDataManager *mgr, QWidget *parent = nullptr);
    void refresh();  // 外部触发刷新（如tab切换时）

private slots:
    void onQueryClicked();
    void onDataSelected(int index);
    void onResetZoom();
    void onSensorSelectionChanged();  // 多选变化处理
    void onDeviceTimeSynced(const QDateTime &deviceTime);  // 设备时间同步后更新时间编辑器

private:
    void buildUi();
    void updateChart(const QList<QPair<QDateTime, SensorData>> &data);
    void clearChart();
    // 从values中计算去掉异常值后的Y轴范围（忽略最高/最低各5%的点）
    void calcYRange(const QVector<double> &values, double &yMin, double &yMax);
    // 设置信息提示文本和颜色
    void setInfo(const QString &text, const QString &color);
    // 更新传感器选择框的显示文本
    void updateSensorComboText();

    SensorDataManager *m_mgr;

    QComboBox          *m_sensorCombo;     // 传感器多选下拉框
    QStandardItemModel *m_sensorModel;      // 多选模型
    QDateTimeEdit      *m_startEdit;        // 起始时间
    QDateTimeEdit      *m_endEdit;          // 结束时间
    QPushButton        *m_queryBtn;          // 查询按钮
    QPushButton        *m_resetBtn;         // 重置缩放按钮
    QLabel             *m_infoLabel;         // 状态提示

    QChart         *m_chart;
    ChartView      *m_chartView;   // 自定义，支持 tooltip + 十字线
    QLineSeries    *m_series;
    QDateTimeAxis  *m_axisX;       // X轴（时间），复用不重建
    QValueAxis     *m_axisY;        // Y轴（数值），复用不重建

    QVector<QPointF> m_currentPoints;  // 当前数据点，用于缩放重置
    double           m_origYMin = 0;
    double           m_origYMax = 100;
    QStringList      m_selectedKeys;   // 当前选中的数据类型key列表
    QString          m_currentKey;     // 当前数据类型key（单选兼容）
    QString          m_currentUnit;    // 当前单位
    QMap<QString, QLineSeries*> m_seriesMap;  // 多数据系列
};
