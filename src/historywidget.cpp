#include "historywidget.h"
#include <QDateTimeAxis>
#include <QValueAxis>
#include <QPen>
#include <QBrush>
#include <QDebug>
#include <QMouseEvent>
#include <QToolTip>
#include <QLineEdit>
#include <cfloat>
#include <algorithm>
#include <limits>

// 下拉选项的显示名、对应的SensorData字段、单位、颜色
struct DataType {
    QString name;
    QString unit;
    QColor color;
};

static const QMap<QString, DataType> DATA_TYPES = {
    {"temperature", {"温度",    "°C",   QColor("#fb923c")}},
    {"humidity",    {"湿度",    "%RH",  QColor("#38bdf8")}},
    {"pressure",    {"大气压",  "hPa",  QColor("#34d399")}},
    {"co2",         {"CO₂浓度", "ppm",  QColor("#a78bfa")}},
    {"gas",         {"可燃气体","ppm",  QColor("#f97316")}},
    {"light",       {"光照强度","Lux",  QColor("#facc15")}},
};

static double sensorValue(const SensorData &sd, const QString &key)
{
    if (key == "temperature") return sd.temperature;
    if (key == "humidity")    return sd.humidity;
    if (key == "pressure")    return sd.pressure;
    if (key == "co2")         return sd.co2;
    if (key == "gas")         return sd.gas;
    if (key == "light")       return sd.light;
    return 0.0;
}

HistoryWidget::HistoryWidget(SensorDataManager *mgr, QWidget *parent)
    : QWidget(parent)
    , m_mgr(mgr)
    , m_series(nullptr)
    , m_chart(nullptr)
    , m_chartView(nullptr)
    , m_axisX(nullptr)
    , m_axisY(nullptr)
    , m_sensorModel(nullptr)
{
    buildUi();

    // 监听设备时间同步信号，同步后更新时间编辑器
    if (m_mgr) {
        connect(m_mgr, &SensorDataManager::deviceTimeSynced,
                this, &HistoryWidget::onDeviceTimeSynced);
    }
}

void HistoryWidget::refresh()
{
    // 刷新时同步时间编辑器的默认值为设备时间
    if (m_mgr) {
        QDateTime devTime = m_mgr->currentTime();
        m_endEdit->setDateTime(devTime);
        m_startEdit->setDateTime(devTime.addDays(-1));
    }
    onQueryClicked();
}

// ─────────────────────────────────────────────────────────────
//  UI 构建（只执行一次）
// ─────────────────────────────────────────────────────────────
void HistoryWidget::buildUi()
{
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(12, 12, 12, 12);
    rootLayout->setSpacing(10);

    // ── 查询条件区 ──────────────────────────────────
    auto *queryBox = new QGroupBox("📊 历史数据查询", this);
    queryBox->setStyleSheet(
        "QGroupBox {"
        "  background: qlineargradient(x1:0, y1:0, x2:1, y2:1,"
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
    auto *queryLayout = new QHBoxLayout(queryBox);
    queryLayout->setContentsMargins(14, 10, 14, 10);
    queryLayout->setSpacing(12);

    // ── 传感器多选下拉框 ──
    m_sensorCombo = new QComboBox(queryBox);
    m_sensorCombo->setFixedHeight(36);
    m_sensorCombo->setMinimumWidth(180);
    m_sensorCombo->setEditable(true);
    m_sensorCombo->lineEdit()->setReadOnly(true);
    m_sensorCombo->lineEdit()->setText("请选择传感器（可多选）");
    m_sensorCombo->lineEdit()->setStyleSheet(
        "QLineEdit { background: #ffffff; color: #8ab89a; border: none; padding: 0 10px; font-size: 12px; }"
    );

    // 创建多选模型
    m_sensorModel = new QStandardItemModel(this);

    // 使用独立的 QListView
    QListView *listView = new QListView();
    listView->setFixedWidth(200);
    listView->setWindowFlags(Qt::Popup);
    listView->setStyleSheet(
        "QListView { background: #ffffff; border-radius: 8px; border: 1px solid #c7f1d4; }"
        "QListView::item { padding: 8px 12px; min-height: 28px; border-bottom: 1px solid #f0fdf4; }"
        "QListView::item:hover { background: #ecfff4; }"
        "QListView::item:selected { background: #a6f0c8; color: #1f5e36; }"
        "QListView::item:checked { background: #dcfce7; color: #1f5e36; font-weight: bold; }"
    );
    m_sensorCombo->setView(listView);
    m_sensorCombo->setModel(m_sensorModel);

    // 添加各传感器选项
    for (auto it = DATA_TYPES.begin(); it != DATA_TYPES.end(); ++it) {
        QStandardItem *item = new QStandardItem(it.value().name);
        item->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled);
        item->setData(Qt::Unchecked, Qt::CheckStateRole);
        item->setData(it.key(), Qt::UserRole);  // 保存key便于查找
        m_sensorModel->appendRow(item);
    }

    m_sensorCombo->setStyleSheet(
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
        "QComboBox::down-arrow {"
        "  image: none; border-left: 5px solid transparent;"
        "  border-right: 5px solid transparent; border-top: 6px solid #1f5e36;"
        "  margin-right: 8px;"
        "}"
    );

    connect(m_sensorModel, &QStandardItemModel::itemChanged,
            this, &HistoryWidget::onSensorSelectionChanged);

    // ── 起始时间（使用设备同步时间） ──
    QDateTime initTime = m_mgr ? m_mgr->currentTime() : QDateTime::currentDateTime();
    auto *startLabel = new QLabel("起始：", queryBox);
    startLabel->setStyleSheet("color:#1f5e36; font-size:12px;");
    m_startEdit = new QDateTimeEdit(initTime.addDays(-1), queryBox);
    m_startEdit->setCalendarPopup(true);
    m_startEdit->setDisplayFormat("yyyy-MM-dd HH:mm");
    m_startEdit->setFixedHeight(36);
    m_startEdit->setStyleSheet(
        "QDateTimeEdit {"
        "  background: #ffffff; color: #1f5e36;"
        "  border: 1px solid #c7f1d4; border-radius: 8px;"
        "  padding: 0 10px; font-size: 12px;"
        "}"
        "QDateTimeEdit:focus { border: 1.5px solid #3dc57a; background: #ecfff4; }"
    );

    // ── 结束时间（使用设备同步时间） ──
    auto *endLabel = new QLabel("结束：", queryBox);
    endLabel->setStyleSheet("color:#1f5e36; font-size:12px;");
    m_endEdit = new QDateTimeEdit(initTime, queryBox);
    m_endEdit->setCalendarPopup(true);
    m_endEdit->setDisplayFormat("yyyy-MM-dd HH:mm");
    m_endEdit->setFixedHeight(36);
    m_endEdit->setStyleSheet(
        "QDateTimeEdit {"
        "  background: #ffffff; color: #1f5e36;"
        "  border: 1px solid #c7f1d4; border-radius: 8px;"
        "  padding: 0 10px; font-size: 12px;"
        "}"
        "QDateTimeEdit:focus { border: 1.5px solid #3dc57a; background: #ecfff4; }"
    );

    // ── 查询按钮 ──
    m_queryBtn = new QPushButton("查 询", queryBox);
    m_queryBtn->setFixedSize(90, 36);
    m_queryBtn->setCursor(Qt::PointingHandCursor);
    m_queryBtn->setStyleSheet(
        "QPushButton {"
        "  background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "    stop:0 #b9f3cd, stop:1 #86e7a6);"
        "  color: #ffffff; border-radius: 10px;"
        "  font-weight: bold; border: none;"
        "  letter-spacing: 1px; font-size: 13px;"
        "}"
        "QPushButton:hover { background: #9de7b5; }"
        "QPushButton:pressed { background: #6fca8f; }"
    );
    connect(m_queryBtn, &QPushButton::clicked, this, &HistoryWidget::onQueryClicked);

    // ── 重置缩放按钮 ──
    m_resetBtn = new QPushButton("重置缩放", queryBox);
    m_resetBtn->setFixedSize(90, 36);
    m_resetBtn->setCursor(Qt::PointingHandCursor);
    m_resetBtn->setEnabled(false);
    m_resetBtn->setStyleSheet(
        "QPushButton {"
        "  background: #ffffff; color: #1f5e36;"
        "  border: 1.5px solid #86e7a6; border-radius: 10px;"
        "  font-weight: bold; font-size: 12px;"
        "}"
        "QPushButton:hover { background: #ecfff4; }"
        "QPushButton:pressed { background: #d0f5de; }"
        "QPushButton:disabled { color: #c0d8c5; border-color: #c0d8c5; }"
    );
    connect(m_resetBtn, &QPushButton::clicked, this, &HistoryWidget::onResetZoom);

    queryLayout->addWidget(m_sensorCombo);
    queryLayout->addWidget(startLabel);
    queryLayout->addWidget(m_startEdit);
    queryLayout->addWidget(endLabel);
    queryLayout->addWidget(m_endEdit);
    queryLayout->addWidget(m_queryBtn);
    queryLayout->addWidget(m_resetBtn);
    queryLayout->addStretch();

    rootLayout->addWidget(queryBox);

    // ── 信息提示 ──────────────────────────────────────
    m_infoLabel = new QLabel("请选择传感器后点击「查询」", this);
    m_infoLabel->setStyleSheet("color:#8ab89a; font-size:12px; padding:4px 8px;");
    rootLayout->addWidget(m_infoLabel);

    // ── 图表区 ────────────────────────────────────────
    m_chart = new QChart();
    m_chart->setTitle("");  // 不显示标题
    m_chart->setAnimationOptions(QChart::SeriesAnimations);
    m_chart->setBackgroundBrush(QBrush(QColor("#f8fffe")));

    // 预创建单个默认series
    m_series = new QLineSeries();
    m_chart->addSeries(m_series);

    // 预创建坐标轴
    m_axisX = new QDateTimeAxis;
    m_axisX->setFormat("MM-dd\nHH:mm");
    m_axisX->setTitleText("时间");
    m_axisX->setLabelsColor(QColor("#1a3c2a"));
    m_axisX->setTitleBrush(QBrush(QColor("#1a3c2a")));
    m_axisX->setGridLineColor(QColor("#d1fae5"));
    m_chart->addAxis(m_axisX, Qt::AlignBottom);
    m_series->attachAxis(m_axisX);

    m_axisY = new QValueAxis;
    m_axisY->setTitleText("数值");
    m_axisY->setLabelsColor(QColor("#1a3c2a"));
    m_axisY->setTitleBrush(QBrush(QColor("#1a3c2a")));
    m_axisY->setGridLineColor(QColor("#d1fae5"));
    m_chart->addAxis(m_axisY, Qt::AlignLeft);
    m_series->attachAxis(m_axisY);

    m_chartView = new ChartView(this);
    m_chartView->setChart(m_chart);
    m_chartView->setRenderHint(QPainter::Antialiasing);
    m_chartView->setRubberBand(QChartView::RectangleRubberBand);
    m_chartView->setDragMode(QGraphicsView::ScrollHandDrag);
    m_chartView->setCursor(Qt::ArrowCursor);
    m_chartView->bindSeries(m_series, m_axisX, m_axisY, QString(), QString());

    rootLayout->addWidget(m_chartView, 1);
}

// ─────────────────────────────────────────────────────────────
//  查询按钮 - 支持多选数据
// ─────────────────────────────────────────────────────────────
void HistoryWidget::onQueryClicked()
{
    if (!m_mgr) {
        setInfo("⚠ 数据管理器未初始化！", "#f87171");
        return;
    }

    // 检查是否选择了传感器
    if (m_selectedKeys.isEmpty()) {
        setInfo("⚠ 请至少选择一个传感器！", "#f87171");
        return;
    }

    QDateTime start = m_startEdit->dateTime();
    QDateTime end   = m_endEdit->dateTime();
    if (start >= end) {
        setInfo("⚠ 起始时间必须早于结束时间！", "#f87171");
        return;
    }

    // 收集时间范围内的所有数据
    QList<QPair<QDateTime, SensorData>> filtered;
    QDate startD = start.date();
    QDate endD   = end.date();
    for (QDate d = startD; d <= endD; d = d.addDays(1)) {
        filtered.append(m_mgr->getHistoryDataByDate(d));
    }

    // 按时间过滤
    QList<QPair<QDateTime, SensorData>> withinRange;
    for (const auto &p : filtered) {
        if (p.first >= start && p.first <= end)
            withinRange.append(p);
    }

    if (withinRange.isEmpty()) {
        clearChart();
        setInfo(QString("📭 在 %1 ~ %2 范围内没有找到数据")
                    .arg(start.toString("MM-dd HH:mm"))
                    .arg(end.toString("MM-dd HH:mm")), "#f87171");
        m_resetBtn->setEnabled(false);
        return;
    }

    // 清空旧的系列
    for (auto *s : m_seriesMap.values()) {
        m_chart->removeSeries(s);
        delete s;
    }
    m_seriesMap.clear();

    // 为每个选中的数据创建系列
    double yMin = 0, yMax = 100;
    for (const QString &key : m_selectedKeys) {
        auto it = DATA_TYPES.find(key);
        if (it == DATA_TYPES.end()) continue;

        const DataType &dt = it.value();

        // 收集数据点
        QVector<QPointF> pts;
        pts.reserve(withinRange.size());
        for (const auto &p : withinRange) {
            pts.append(QPointF(p.first.toMSecsSinceEpoch(), sensorValue(p.second, key)));
        }

        if (pts.isEmpty()) continue;

        // 创建新系列
        QLineSeries *series = new QLineSeries();
        series->replace(pts);
        series->setName(dt.name);
        series->setColor(dt.color);
        series->setPen(QPen(dt.color, 2));
        m_chart->addSeries(series);
        series->attachAxis(m_axisX);
        series->attachAxis(m_axisY);

        m_seriesMap[key] = series;

        // 第一个系列用于兼容旧接口（单曲线模式）
        if (m_seriesMap.count() == 1) {
            m_series = series;
            m_currentUnit = dt.unit;
        }

        // 更新Y轴范围
        double sMin, sMax;
        QVector<double> values;
        for (const QPointF &p : pts) values.append(p.y());
        calcYRange(values, sMin, sMax);
        yMin = qMin(yMin, sMin);
        yMax = qMax(yMax, sMax);

        // 保存第一个系列的数据用于重置
        if (m_seriesMap.count() == 1) {
            m_currentPoints = pts;
            m_origYMin = sMin;
            m_origYMax = sMax;
        }
    }

    // 设置坐标轴
    if (!withinRange.isEmpty()) {
        QDateTime first = withinRange.first().first;
        QDateTime last = withinRange.last().first;
        m_axisX->setRange(first, last);
    }
    m_axisY->setRange(yMin, yMax);

    // 隐藏图例（传感器名称已在标题中显示）
    m_chart->legend()->hide();

    // 隐藏图表标题
    m_chart->setTitle("");

    // 绑定多曲线到 ChartView，用于多数据 tooltip 显示
    {
        QMap<QString, ChartView::SeriesInfo> infoMap;
        for (auto it = m_seriesMap.begin(); it != m_seriesMap.end(); ++it) {
            const DataType &dt2 = DATA_TYPES.value(it.key());
            ChartView::SeriesInfo si;
            si.series = it.value();
            si.name   = dt2.name;
            si.unit   = dt2.unit;
            si.color  = dt2.color;
            infoMap[it.key()] = si;
        }
        m_chartView->bindSeriesMap(infoMap);
    }

    setInfo(QString("✅ 已加载 %1 条记录，%2 个传感器（%3 ~ %4）")
                .arg(withinRange.size())
                .arg(m_selectedKeys.size())
                .arg(start.toString("MM-dd HH:mm"))
                .arg(end.toString("MM-dd HH:mm")), "#34d399");
    m_resetBtn->setEnabled(true);
}

void HistoryWidget::setInfo(const QString &text, const QString &color)
{
    m_infoLabel->setText(text);
    m_infoLabel->setStyleSheet(
        QString("color:%1; font-size:12px; padding:4px 8px;").arg(color));
}

// ─────────────────────────────────────────────────────────────
//  传感器多选变化处理
// ─────────────────────────────────────────────────────────────
void HistoryWidget::onSensorSelectionChanged()
{
    // 收集已选中的传感器类型
    m_selectedKeys.clear();
    for (int i = 0; i < m_sensorModel->rowCount(); i++) {
        QStandardItem *it = m_sensorModel->item(i);
        if (it->data(Qt::CheckStateRole).toInt() == Qt::Checked) {
            QString key = it->data(Qt::UserRole).toString();
            if (!key.isEmpty()) {  // 跳过可能的空项
                m_selectedKeys.append(key);
            }
        }
    }

    // 更新下拉框显示文本
    updateSensorComboText();
}

// ─────────────────────────────────────────────────────────────
//  设备时间同步后，更新时间编辑器默认值
// ─────────────────────────────────────────────────────────────
void HistoryWidget::onDeviceTimeSynced(const QDateTime &deviceTime)
{
    if (!deviceTime.isValid()) return;

    // 更新结束时间为设备当前时间，起始时间为设备时间前1天
    m_endEdit->setDateTime(deviceTime);
    m_startEdit->setDateTime(deviceTime.addDays(-1));

    qDebug() << "[HistoryWidget] 设备时间同步，更新查询时间范围:"
             << deviceTime.toString("yyyy-MM-dd HH:mm:ss");
}

// ─────────────────────────────────────────────────────────────
//  更新传感器选择框的显示文本（不再显示顶部指示器）
// ─────────────────────────────────────────────────────────────
void HistoryWidget::updateSensorComboText()
{
    if (m_selectedKeys.isEmpty()) {
        m_sensorCombo->lineEdit()->setText("请选择传感器（可多选）");
        m_sensorCombo->lineEdit()->setStyleSheet(
            "QLineEdit { background: #ffffff; color: #8ab89a; border: none; padding: 0 10px; font-size: 12px; }"
        );
    } else {
        QStringList names;
        for (const QString &key : m_selectedKeys) {
            auto it = DATA_TYPES.find(key);
            if (it != DATA_TYPES.end())
                names.append(it.value().name);
        }
        m_sensorCombo->lineEdit()->setText(names.join("、"));
        m_sensorCombo->lineEdit()->setStyleSheet(
            "QLineEdit { background: #ecfff4; color: #1f5e36; border: none; padding: 0 10px; font-size: 12px; }"
        );
    }
}

// ─────────────────────────────────────────────────────────────
//  数据类型切换 → 已有数据时自动刷新（已废弃，由onSensorSelectionChanged替代）
// ─────────────────────────────────────────────────────────────
void HistoryWidget::onDataSelected(int)
{
    // 已改为多选，此函数保留但不再使用
}

// ─────────────────────────────────────────────────────────────
//  重置缩放 → 恢复原始视图
// ─────────────────────────────────────────────────────────────
void HistoryWidget::onResetZoom()
{
    if (m_currentPoints.isEmpty())
        return;

    if (m_axisX->max() != m_axisX->min()) {
        m_axisX->setRange(
            QDateTime::fromMSecsSinceEpoch(m_currentPoints.first().x()),
            QDateTime::fromMSecsSinceEpoch(m_currentPoints.last().x())
        );
    }
    m_axisY->setRange(m_origYMin, m_origYMax);
}

// ─────────────────────────────────────────────────────────────
//  清空图表（清空所有系列，保留坐标轴）
// ─────────────────────────────────────────────────────────────
void HistoryWidget::clearChart()
{
    // 清空多系列
    for (auto *s : m_seriesMap.values()) {
        m_chart->removeSeries(s);
        delete s;
    }
    m_seriesMap.clear();

    // 清空默认系列
    if (m_series) {
        m_series->clear();
    }
    m_currentPoints.clear();

    m_chart->setTitle("");  // 清空标题
    m_chart->legend()->hide();
    m_resetBtn->setEnabled(false);
    m_chartView->clearCrosshair();
    // 清空多曲线绑定
    m_chartView->bindSeriesMap(QMap<QString, ChartView::SeriesInfo>());
}

// ─────────────────────────────────────────────────────────────
//  更新图表（单个数据，已保留用于兼容性）
// ─────────────────────────────────────────────────────────────
void HistoryWidget::updateChart(const QList<QPair<QDateTime, SensorData>> &data)
{
    if (m_selectedKeys.isEmpty()) return;
    const QString key = m_selectedKeys.first();

    auto it = DATA_TYPES.find(key);
    if (it == DATA_TYPES.end())
        return;

    const DataType &dt = it.value();
    m_currentKey  = key;
    m_currentUnit = dt.unit;

    // ── 收集数据点 ──────────────────────────────────────
    QVector<QPointF> pts;
    pts.reserve(data.size());
    for (const auto &p : data) {
        pts.append(QPointF(p.first.toMSecsSinceEpoch(), sensorValue(p.second, key)));
    }

    // ── 复用 series，批量替换数据 ──────────────────────
    m_series->replace(pts);
    m_series->setColor(dt.color);
    m_series->setPen(QPen(dt.color, 2));

    // 保存当前点，用于重置缩放
    m_currentPoints = pts;

    // ── 更新坐标轴标题 ──────────────────────────────────
    m_axisY->setTitleText(QString("%1 [%2]").arg(dt.name, dt.unit));

    // ── X轴范围 ─────────────────────────────────────────
    if (!pts.isEmpty()) {
        m_axisX->setRange(
            QDateTime::fromMSecsSinceEpoch(pts.first().x()),
            QDateTime::fromMSecsSinceEpoch(pts.last().x())
        );
    }

    // ── Y轴范围 ─────────────────────────────────────────
    QVector<double> values;
    values.reserve(pts.size());
    for (const QPointF &p : pts)
        values.append(p.y());

    double yMin, yMax;
    calcYRange(values, yMin, yMax);
    m_axisY->setRange(yMin, yMax);

    // 保存原始范围
    m_origYMin = yMin;
    m_origYMax = yMax;

    m_chart->setTitle("");  // 不显示标题

    // 重新绑定 tooltip
    m_chartView->bindSeries(m_series, m_axisX, m_axisY, dt.unit, dt.name);
}

// ─────────────────────────────────────────────────────────────
//  计算Y轴范围：排序后忽略最高/最低各5%的异常点
// ─────────────────────────────────────────────────────────────
void HistoryWidget::calcYRange(const QVector<double> &values, double &yMin, double &yMax)
{
    if (values.isEmpty()) {
        yMin = 0; yMax = 100;
        return;
    }

    QVector<double> sorted = values;
    std::sort(sorted.begin(), sorted.end());

    int n = sorted.size();
    // 跳过两端各5%的异常点（最少跳过1个）
    int skip = qMax(1, n / 20);
    int lo = skip;
    int hi = n - 1 - skip;

    double vMin = sorted[lo];
    double vMax = sorted[hi];

    // 避免全相同值时 range 为0
    double margin = (vMax - vMin) * 0.1;
    if (margin < 0.01) margin = 1.0;

    yMin = vMin - margin;
    yMax = vMax + margin;
}
