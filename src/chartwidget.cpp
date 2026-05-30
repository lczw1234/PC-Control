#include "chartwidget.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QFont>
#include <QPainter>
#include <QPen>
#include <QMap>
#include <QPair>
#include <cmath>
#include <QDebug>
#include <QListView>
#include <QTimer>
#include <QScrollBar>
#include <QAbstractItemView>
#include <QIcon>

// ═══════════════════════════════════════════════════════════════════
// 全局调色盘：白色 + 嫩绿色主题
// ═══════════════════════════════════════════════════════════════════
namespace Palette {
    // 背景色
    static const QString BG_PAGE      = "#f0faf4";   // 页面浅绿白
    static const QString BG_CARD      = "#ffffff";   // 卡片纯白
    static const QString BG_CHART     = "#f8fffe";   // 图表区域
    static const QString BG_INPUT     = "#ffffff";   // 输入框白色
    static const QString BG_INPUT_HVR = "#e8f8f0";   // 输入框悬停浅绿
    static const QString BG_BTN       = "#2ecc71";   // 按钮主绿
    static const QString BG_BTN_HVR   = "#27ae60";   // 按钮深绿
    static const QString BG_BTN_PRE   = "#1e8449";   // 按钮按下更深
    static const QString BG_CAL_SEL   = "#2ecc71";   // 日历选中绿

    // 文字色
    static const QString TXT_PRIMARY  = "#1a3c2a";   // 主文字深绿黑
    static const QString TXT_LABEL    = "#2d6a4f";   // 标签绿
    static const QString TXT_AXIS     = "#2d6a4f";   // 坐标轴文字
    static const QString TXT_BTN      = "#ffffff";   // 按钮文字白
    static const QString TXT_TITLE    = "#1a3c2a";   // 图表标题

    // 边框色
    static const QString BORDER       = "#a8d8ba";   // 浅绿边框
    static const QString BORDER_FOCUS = "#2ecc71";   // 聚焦绿边框
    static const QString BORDER_CHART = "#c8ecd5";   // 图表边框

    // 图表内部色
    static const QString GRID_LINE    = "#d4edd9";   // 网格线浅绿
    static const QString CHART_BG     = "#f8fffe";   // 图表背景

    // 缩放按钮
    static const QString ZOOM_BTN     = "#e8f8f0";
    static const QString ZOOM_BTN_HVR = "#2ecc71";
    static const QString ZOOM_TXT     = "#2d6a4f";
    static const QString ZOOM_TXT_HVR = "#ffffff";
}

// ═══════════════════════════════════════════════════════════════════
// 日历弹窗样式：嫩绿 + 白色
// ═══════════════════════════════════════════════════════════════════
static const QString kCalendarStyle =
    // 日历总容器
    "QCalendarWidget QWidget {"
    "  alternate-background-color: #f0fcf7;"
    "}"
    "QCalendarWidget {"
    "  background-color: #ffffff;"
    "  border: 1px solid #c8ecd5;"
    "  border-radius: 8px;"
    "}"
    // 日历顶部导航栏
    "QCalendarWidget QWidget#qt_calendar_navigationbar {"
    "  background: #f4fbf6;"
    "  border-bottom: 1px solid #c8ecd5;"
    "  border-radius: 0px;"
    "}"
    // 月份/年份按钮
    "QCalendarWidget QToolButton {"
    "  color: #166534;"
    "  background: transparent;"
    "  font-size: 13px;"
    "  font-weight: bold;"
    "  border: none;"
    "  padding: 4px 8px;"
    "  border-radius: 4px;"
    "}"
    "QCalendarWidget QToolButton:hover {"
    "  background: #d9f9e6;"
    "  color: #14532d;"
    "}"
    "QCalendarWidget QMenu {"
    "  background-color: #ffffff;"
    "  border: 1px solid #c8ecd5;"
    "  padding: 4px 0;"
    "}"
    "QCalendarWidget QMenu::item {"
    "  background: transparent;"
    "  color: #14532d;"
    "  padding: 4px 16px;"
    "}"
    "QCalendarWidget QMenu::item:selected {"
    "  background: #bbf7d0;"
    "  color: #14532d;"
    "}"
    // 左右翻页箭头
    "QCalendarWidget QToolButton#qt_calendar_prevmonth,"
    "QCalendarWidget QToolButton#qt_calendar_nextmonth {"
    "  color: #16a34a;"
    "  font-size: 14px;"
    "  qproperty-icon: none;"
    "}"
    // 星期头（周一~周日）
    "QCalendarWidget QWidget { color: #14532d; }"
    "QCalendarWidget QAbstractItemView {"
    "  background-color: #ffffff;"
    "  color: #14532d;"
    "  selection-background-color: #bbf7d0;"
    "  selection-color: #0f172a;"
    "  outline: none;"
    "  font-size: 12px;"
    "}"
    "QCalendarWidget QAbstractItemView:enabled {"
    "  color: #14532d;"
    "}"
    "QCalendarWidget QAbstractItemView:disabled {"
    "  color: #ffffff;"
    "}"
    "QCalendarWidget QAbstractItemView#qt_calendar_calendarview {"
    "  gridline-color: #d4edd9;"
    "}";

// ─────────────────────────────────────────────────────────────────
// 日期/时间编辑器公共样式
// ─────────────────────────────────────────────────────────────────
static const QString kDateEditStyle =
    "QDateEdit {"
    "  background: " + Palette::BG_INPUT + ";"
    "  color: " + Palette::TXT_PRIMARY + ";"
    "  border: 1px solid " + Palette::BORDER + ";"
    "  border-radius: 6px;"
    "  padding: 0 8px;"
    "  font-size: 12px;"
    "  font-weight: bold;"
    "  selection-background-color: " + Palette::BG_CAL_SEL + ";"
    "  selection-color: #fff;"
    "}"
    "QDateEdit:hover {"
    "  border: 1px solid " + Palette::BORDER_FOCUS + ";"
    "  background: " + Palette::BG_INPUT_HVR + ";"
    "}"
    "QDateEdit:focus {"
    "  border: 1px solid " + Palette::BORDER_FOCUS + ";"
    "}"
    "QDateEdit::drop-down {"
    "  subcontrol-origin: padding;"
    "  subcontrol-position: center right;"
    "  width: 28px;"
    "  border-left: 1px solid " + Palette::BORDER + ";"
    "  border-top-right-radius: 6px;"
    "  border-bottom-right-radius: 6px;"
    "  background: " + Palette::BG_INPUT_HVR + ";"
    "}"
    "QDateEdit::down-arrow {"
    "  image: url(:/dropdown_arrow.svg);"
    "  width: 12px;"
    "  height: 8px;"
    "}"
    + kCalendarStyle;

static const QString kTimeEditStyle =
    "QDateTimeEdit {"
    "  background: " + Palette::BG_INPUT + ";"
    "  color: " + Palette::TXT_PRIMARY + ";"
    "  border: 1px solid " + Palette::BORDER + ";"
    "  border-radius: 6px;"
    "  padding: 0 8px;"
    "  font-size: 12px;"
    "  font-weight: bold;"
    "  selection-background-color: " + Palette::BG_CAL_SEL + ";"
    "  selection-color: #fff;"
    "}"
    "QDateTimeEdit:hover {"
    "  border: 1px solid " + Palette::BORDER_FOCUS + ";"
    "  background: " + Palette::BG_INPUT_HVR + ";"
    "}"
    "QDateTimeEdit:focus {"
    "  border: 1px solid " + Palette::BORDER_FOCUS + ";"
    "}"
    "QDateTimeEdit::drop-down {"
    "  subcontrol-origin: padding;"
    "  subcontrol-position: center right;"
    "  width: 28px;"
    "  border-left: 1px solid " + Palette::BORDER + ";"
    "  border-top-right-radius: 6px;"
    "  border-bottom-right-radius: 6px;"
    "  background: " + Palette::BG_INPUT_HVR + ";"
    "}"
    "QDateTimeEdit::drop-down:hover {"
    "  background: #d9f9e6;"
    "}"
    "QDateTimeEdit::down-arrow {"
    "  image: url(:/dropdown_arrow.svg);"
    "  width: 12px;"
    "  height: 8px;"
    "}"
    "QDateTimeEdit::up-button, QDateTimeEdit::down-button {"
    "  width: 0;"
    "  height: 0;"
    "  border: none;"
    "}";

// ═══════════════════════════════════════════════════════════════════
// AxisZoomBar 实现
// ═══════════════════════════════════════════════════════════════════
static QString zoomBtnStyle()
{
    return QString(
        "QPushButton {"
        "  background: %1;"
        "  color: %2;"
        "  border: 1px solid %3;"
        "  border-radius: 4px;"
        "  font-size: 14px;"
        "  font-weight: bold;"
        "  min-width: 24px;"
        "  min-height: 22px;"
        "  padding: 0;"
        "}"
        "QPushButton:hover {"
        "  background: %4;"
        "  color: %5;"
        "  border-color: %6;"
        "}"
        "QPushButton:pressed { background: %7; }"
    )
    .arg(Palette::ZOOM_BTN, Palette::ZOOM_TXT, Palette::BORDER,
         Palette::ZOOM_BTN_HVR, Palette::ZOOM_TXT_HVR, Palette::BORDER_FOCUS,
         Palette::BG_BTN_HVR);
}

AxisZoomBar::AxisZoomBar(Qt::Orientation orientation, QWidget *parent)
    : QWidget(parent)
{
    QString btnSS = zoomBtnStyle();
    m_btnIn    = new QPushButton(QIcon(":/zoom_in.svg"), "", this);
    m_btnOut   = new QPushButton(QIcon(":/zoom_out.svg"), "", this);
    m_btnReset = new QPushButton(QIcon(":/reset.svg"), "", this);
    m_btnIn->setStyleSheet(btnSS);
    m_btnOut->setStyleSheet(btnSS);
    m_btnReset->setStyleSheet(btnSS);
    m_btnIn->setToolTip("放大");
    m_btnOut->setToolTip("缩小");
    m_btnReset->setToolTip("重置视图");
    m_btnIn->setCursor(Qt::PointingHandCursor);
    m_btnOut->setCursor(Qt::PointingHandCursor);
    m_btnReset->setCursor(Qt::PointingHandCursor);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(2, 2, 2, 2);
    layout->setSpacing(3);

    if (orientation == Qt::Horizontal) {
        // X轴：水平排列，放在图表下方中央
        layout->addStretch();
        layout->addWidget(m_btnOut);
        layout->addWidget(m_btnReset);
        layout->addWidget(m_btnIn);
        layout->addStretch();
    } else {
        // Y轴：垂直排列，放在图表左侧中央
        auto *vl = new QVBoxLayout();
        vl->setContentsMargins(0, 0, 0, 0);
        vl->setSpacing(3);
        vl->addStretch();
        vl->addWidget(m_btnIn);
        vl->addWidget(m_btnReset);
        vl->addWidget(m_btnOut);
        vl->addStretch();
        delete layout;
        setLayout(vl);
    }

    setStyleSheet("background: transparent;");

    connect(m_btnIn,    &QPushButton::clicked, this, &AxisZoomBar::zoomIn);
    connect(m_btnOut,   &QPushButton::clicked, this, &AxisZoomBar::zoomOut);
    connect(m_btnReset, &QPushButton::clicked, this, &AxisZoomBar::resetZoom);
}

// ═══════════════════════════════════════════════════════════════════
// ZoomChartView 实现
// ═══════════════════════════════════════════════════════════════════
ZoomChartView::ZoomChartView(QChart *chart, QWidget *parent)
    : QChartView(chart, parent)
{
    setRubberBand(QChartView::RectangleRubberBand);
    setDragMode(QGraphicsView::NoDrag);
}

void ZoomChartView::scaleAxis(QAbstractAxis *axis, double factor, double pivot)
{
    if (auto *axX = qobject_cast<QDateTimeAxis*>(axis)) {
        qint64 minMs  = axX->min().toMSecsSinceEpoch();
        qint64 maxMs  = axX->max().toMSecsSinceEpoch();
        qint64 piv    = static_cast<qint64>(pivot);
        qint64 newMin = static_cast<qint64>(piv + (minMs - piv) * factor);
        qint64 newMax = static_cast<qint64>(piv + (maxMs - piv) * factor);
        if (newMax > newMin + 1000)
            axX->setRange(QDateTime::fromMSecsSinceEpoch(newMin),
                          QDateTime::fromMSecsSinceEpoch(newMax));
    } else if (auto *axY = qobject_cast<QValueAxis*>(axis)) {
        double minV   = axY->min();
        double maxV   = axY->max();
        double newMin = pivot + (minV - pivot) * factor;
        double newMax = pivot + (maxV - pivot) * factor;
        if (newMax > newMin + 1e-9)
            axY->setRange(newMin, newMax);
    }
}

void ZoomChartView::wheelEvent(QWheelEvent *event)
{
    QChart *c = chart();
    if (!c) { QChartView::wheelEvent(event); return; }

    const double factor = (event->angleDelta().y() > 0) ? 0.8 : 1.0 / 0.8;

    QPointF mouseVal = c->mapToValue(c->mapFromScene(mapToScene(event->pos())));

    for (QAbstractAxis *axis : c->axes()) {
        double pivot = (axis->orientation() == Qt::Horizontal)
                     ? mouseVal.x() : mouseVal.y();
        scaleAxis(axis, factor, pivot);
    }
    event->accept();
}

void ZoomChartView::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        emit resetZoomRequested();
    }
    QChartView::mouseDoubleClickEvent(event);
}

void ZoomChartView::mousePressEvent(QMouseEvent *event)
{
    // 左键按下时开始拖动
    if (event->button() == Qt::LeftButton && chart()) {
        m_isDragging = true;
        m_lastMousePos = event->pos();
        setCursor(Qt::ClosedHandCursor);
        event->accept();
    } else {
        QChartView::mousePressEvent(event);
    }
}

void ZoomChartView::mouseMoveEvent(QMouseEvent *event)
{
    if (m_isDragging && chart()) {
        // 计算鼠标移动距离
        QPoint delta = event->pos() - m_lastMousePos;
        m_lastMousePos = event->pos();
        
        // 平移X轴和Y轴
        for (QAbstractAxis *axis : chart()->axes()) {
            if (axis->orientation() == Qt::Horizontal) {
                // X轴平移 - 水平方向
                translateAxis(axis, -delta.x());
            } else {
                // Y轴平移 - 垂直方向（注意Y轴方向是反的）
                translateAxis(axis, delta.y());
            }
        }
        event->accept();
    } else {
        QChartView::mouseMoveEvent(event);
    }
}

void ZoomChartView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_isDragging) {
        m_isDragging = false;
        setCursor(Qt::ArrowCursor);
        event->accept();
    } else {
        QChartView::mouseReleaseEvent(event);
    }
}

// 平移坐标轴
void ZoomChartView::translateAxis(QAbstractAxis *axis, int pixelDelta)
{
    if (!chart()) return;
    
    QRectF plotArea = chart()->plotArea();
    if (plotArea.width() <= 0 || plotArea.height() <= 0) return;
    
    if (auto *axX = qobject_cast<QDateTimeAxis*>(axis)) {
        // X轴：时间轴
        qint64 minMs = axX->min().toMSecsSinceEpoch();
        qint64 maxMs = axX->max().toMSecsSinceEpoch();
        qint64 rangeMs = maxMs - minMs;
        
        // 像素距离转换为时间距离
        double pixelToTime = rangeMs / plotArea.width();
        qint64 timeDelta = static_cast<qint64>(pixelDelta * pixelToTime);
        
        axX->setRange(
            QDateTime::fromMSecsSinceEpoch(minMs - timeDelta),
            QDateTime::fromMSecsSinceEpoch(maxMs - timeDelta)
        );
    } else if (auto *axY = qobject_cast<QValueAxis*>(axis)) {
        // Y轴：数值轴
        double minV = axY->min();
        double maxV = axY->max();
        double rangeV = maxV - minV;
        
        // 像素距离转换为数值距离
        double pixelToValue = rangeV / plotArea.height();
        double valueDelta = pixelDelta * pixelToValue;
        
        axY->setRange(minV - valueDelta, maxV - valueDelta);
    }
}

// ═══════════════════════════════════════════════════════════════════
// ChartWidget 实现
// ═══════════════════════════════════════════════════════════════════
ChartWidget::ChartWidget(QWidget *parent)
    : QWidget(parent)
{
    m_selectedTypes.append(Temperature);
    // 页面整体背景
    setStyleSheet("ChartWidget { background: " + Palette::BG_PAGE + "; }");
    setupUi();
    setupChart();
}

// ─────────────────────────────────────────────────────────────────
// setupUi
// ─────────────────────────────────────────────────────────────────
void ChartWidget::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(8, 6, 8, 6);  // 减小边距，给图表更多空间
    mainLayout->setSpacing(6);

    // ── 顶部控制栏 ──────────────────────────────────────────────
    auto *topLayout = new QHBoxLayout();
    topLayout->setContentsMargins(0, 0, 0, 0);
    topLayout->setSpacing(8);  // 减小间距

    // ── 传感器下拉（无标签）────────────────────────────────────
    m_sensorCombo = new QComboBox(this);
    m_sensorCombo->setFixedHeight(28);  // 从32减小到28
    m_sensorCombo->setFixedWidth(140);   // 从160减小到140
    m_sensorCombo->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    m_sensorCombo->setStyleSheet(
        "QComboBox {"
        "  background: " + Palette::BG_INPUT + ";"
        "  color: " + Palette::TXT_PRIMARY + ";"
        "  border: 1px solid " + Palette::BORDER + ";"
        "  border-radius: 6px;"
        "  padding: 0 8px;"
        "  font-size: 12px;"
        "  font-weight: bold;"
        "}"
        "QComboBox:hover {"
        "  border: 1px solid " + Palette::BORDER_FOCUS + ";"
        "  background: " + Palette::BG_INPUT_HVR + ";"
        "}"
        "QComboBox::drop-down { border: none; width: 20px; }"
        "QComboBox::down-arrow {"
        "  image: url(:/dropdown_arrow.svg);"
        "  width: 12px;"
        "  height: 8px;"
        "}"
    );

    m_sensorModel = new QStandardItemModel(this);
    m_sensorCombo->setModel(m_sensorModel);
    m_sensorCombo->setEditable(true);
    m_sensorCombo->lineEdit()->setReadOnly(true);
    // 关键：让 lineEdit 不接收焦点，防止打开弹出时父窗口滚动
    m_sensorCombo->lineEdit()->setFocusPolicy(Qt::NoFocus);

    // 使用独立的 QListView，设置固定宽度防止撑宽
    QListView *listView = new QListView();
    listView->setFixedWidth(160);
    // 关键：弹出列表是顶层窗口，不会撑开父容器
    listView->setWindowFlags(Qt::Popup);
    listView->setStyleSheet(
        "QListView {"
        "  background: " + Palette::BG_CARD + ";"
        "  color: " + Palette::TXT_PRIMARY + ";"
        "  border: 1px solid " + Palette::BORDER_FOCUS + ";"
        "  border-radius: 6px;"
        "  outline: none;"
        "}"
        "QListView::item { padding: 5px 10px; min-height: 24px; }"
        "QListView::item:hover { background: " + Palette::BG_INPUT_HVR + "; }"
        "QListView::item:selected { background: " + Palette::BG_CAL_SEL + "; color: #fff; }"
    );
    m_sensorCombo->setView(listView);

    // 传感器条目
    // 添加"全选"选项
    QStandardItem *selectAllItem = new QStandardItem("全选");
    selectAllItem->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled);
    selectAllItem->setData(Qt::Unchecked, Qt::CheckStateRole);
    m_sensorModel->appendRow(selectAllItem);
    
    struct SensorItem { QString name; SensorType type; };
    SensorItem items[] = {
        {"温度",     Temperature},
        {"湿度",     Humidity},
        {"气压",     Pressure},
        {"CO2 浓度", CO2},
        {"烟雾颗粒", Smoke},
        {"可燃气体", Gas},
        {"光照强度", Light}
    };
    for (int i = 0; i < 7; i++) {
        QStandardItem *item = new QStandardItem(items[i].name);
        item->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled);
        item->setData(Qt::Unchecked, Qt::CheckStateRole);
        item->setData(static_cast<int>(items[i].type), Qt::UserRole);
        m_sensorModel->appendRow(item);
    }
    m_sensorModel->item(1)->setData(Qt::Checked, Qt::CheckStateRole);

    connect(m_sensorModel, &QStandardItemModel::itemChanged,
            this, &ChartWidget::onSensorSelectionChanged);
    updateSensorComboText();
    topLayout->addWidget(m_sensorCombo);
    topLayout->addSpacing(15);  // 添加一些间距

    // ── 开始日期时间 ────────────────────────────────────────────
    m_startDateTimeEdit = new QDateTimeEdit(QDateTime::currentDateTime(), this);
    m_startDateTimeEdit->setFixedHeight(28);  // 从32减小到28
    m_startDateTimeEdit->setFixedWidth(160);  // 从180减小到160
    m_startDateTimeEdit->setCalendarPopup(true);
    m_startDateTimeEdit->setDisplayFormat("yyyy/M/d HH:mm");
    m_startDateTimeEdit->setStyleSheet(kDateEditStyle);  // 复用日期编辑样式
    connect(m_startDateTimeEdit, &QDateTimeEdit::dateTimeChanged, this, &ChartWidget::onDateChanged);
    topLayout->addWidget(m_startDateTimeEdit);

    // ── "至" 标签 ─────────────────────────────────────────────
    m_toLabel = new QLabel("至", this);
    m_toLabel->setStyleSheet("color:" + Palette::TXT_LABEL + "; font-size:12px; font-weight:bold;");
    topLayout->addWidget(m_toLabel);

    // ── 结束日期时间 ────────────────────────────────────────────
    m_endDateTimeEdit = new QDateTimeEdit(QDateTime::currentDateTime().addSecs(3600), this);  // 默认结束时间比开始时间晚1小时
    m_endDateTimeEdit->setFixedHeight(28);  // 从32减小到28
    m_endDateTimeEdit->setFixedWidth(160);  // 从180减小到160
    m_endDateTimeEdit->setCalendarPopup(true);
    m_endDateTimeEdit->setDisplayFormat("yyyy/M/d HH:mm");
    m_endDateTimeEdit->setStyleSheet(kDateEditStyle);
    topLayout->addWidget(m_endDateTimeEdit);

    // ── 查询按钮 ─────────────────────────────────────────────────
    m_queryBtn = new QPushButton("查  询", this);
    m_queryBtn->setFixedHeight(28);  // 从32减小到28
    m_queryBtn->setFixedWidth(70);   // 从80减小到70
    m_queryBtn->setCursor(Qt::PointingHandCursor);
    m_queryBtn->setStyleSheet(
        "QPushButton {"
        "  background: " + Palette::BG_BTN + ";"
        "  color: " + Palette::TXT_BTN + ";"
        "  border: none;"
        "  border-radius: 6px;"
        "  font-size: 12px;"  // 从13减小到12
        "  font-weight: bold;"
        "  letter-spacing: 1px;"  // 从2减小到1
        "}"
        "QPushButton:hover { background: " + Palette::BG_BTN_HVR + "; }"
        "QPushButton:pressed { background: " + Palette::BG_BTN_PRE + "; }"
    );
    connect(m_queryBtn, &QPushButton::clicked, this, &ChartWidget::onQueryClicked);
    topLayout->addWidget(m_queryBtn);
    topLayout->addStretch();

    // 操作提示（减小字体）
    auto *tipLabel = new QLabel("滚轮缩放 · 双击重置", this);
    tipLabel->setStyleSheet("color:" + Palette::BORDER_FOCUS + "; font-size:11px;");  // 从13减小到11
    topLayout->addWidget(tipLabel);

    mainLayout->addLayout(topLayout);

    // ── 图表区域 ─────────────────────────────────────────────────
    auto *chartFrame = new QFrame(this);
    chartFrame->setStyleSheet(
        "QFrame {"
        "  background: " + Palette::BG_CARD + ";"
        "  border: 1px solid " + Palette::BORDER_CHART + ";"
        "  border-radius: 10px;"
        "}"
    );

    auto *chartLayout = new QGridLayout(chartFrame);
    chartLayout->setContentsMargins(8, 8, 8, 8);  // 减小边距，从10减小到8
    chartLayout->setSpacing(2);

    m_chartView = new ZoomChartView(nullptr, chartFrame);
    m_chartView->setRenderHint(QPainter::Antialiasing);
    m_chartView->setStyleSheet(
        "ZoomChartView, QGraphicsView {"
        "  background: transparent;"
        "  border: none;"
        "}"
    );
    connect(m_chartView, &ZoomChartView::resetZoomRequested,
            this, &ChartWidget::onResetZoom);

    // 网格布局：仅图表本体
    chartLayout->addWidget(m_chartView,  0, 0);
    chartLayout->setColumnStretch(0, 1);
    chartLayout->setRowStretch(0, 1);

    mainLayout->addWidget(chartFrame, 1);
}

void ChartWidget::updateSensorComboText()
{
    QStringList names;
    // 从索引1开始（跳过"全选"项）
    for (int i = 1; i < m_sensorModel->rowCount(); i++) {
        QStandardItem *it = m_sensorModel->item(i);
        if (it->data(Qt::CheckStateRole).toInt() == Qt::Checked)
            names << it->text();
    }
    if (names.isEmpty())
        m_sensorCombo->setEditText("请选择传感器");
    else if (names.size() <= 2)
        m_sensorCombo->setEditText(names.join("、"));
    else
        m_sensorCombo->setEditText(QString("已选 %1 项").arg(names.size()));
}

// ─────────────────────────────────────────────────────────────────
// setupChart
// ─────────────────────────────────────────────────────────────────
void ChartWidget::setupChart()
{
    m_chart = new QChart();
    // 减小边距，给绘图区域更多空间：左边距容纳Y轴标题，底部容纳X轴标签
    m_chart->setMargins(QMargins(70, 10, 20, 80));  // 减小所有边距
    m_chart->setBackgroundVisible(false);   // 用 QFrame 的白色背景
    m_chart->setPlotAreaBackgroundBrush(QBrush(QColor(Palette::CHART_BG)));
    m_chart->setPlotAreaBackgroundVisible(true);

    // 图例 - 增大字体，确保完整显示
    m_chart->legend()->setVisible(true);
    m_chart->legend()->setAlignment(Qt::AlignTop);  // 改到顶部，避免被底部X轴遮挡
    m_chart->legend()->setFont(QFont("Microsoft YaHei", 11));
    m_chart->legend()->setLabelColor(QColor(Palette::TXT_PRIMARY));
    m_chart->legend()->setBrush(QBrush(QColor(Palette::BG_CARD)));
    m_chart->legend()->setMaximumHeight(100);  // 增大高度限制，确保多曲线时完整显示
    m_chart->legend()->setMarkerShape(QLegend::MarkerShapeRectangle);  // 使用矩形图例标记，更清晰

    // ⚠️ 关键：设置chart边距，确保X轴标签有足够的显示空间
    // 上、下边距要足够显示X轴标签和标题（约60px），左边距足够显示Y轴标签
    m_chart->layout()->setContentsMargins(0, 0, 0, 0);  // 移除布局边距
    m_chart->setMargins(QMargins(60, 20, 20, 60));  // 左、上、右、下边距
    m_axisX = new QDateTimeAxis();
    m_axisX->setFormat("HH:mm");  // 时间格式：小时:分钟
    m_axisX->setTitleText("时间");
    m_axisX->setTitleVisible(true);
    m_axisX->setTitleFont(QFont("Microsoft YaHei", 10, QFont::Bold));
    m_axisX->setTitleBrush(QBrush(QColor(Palette::TXT_AXIS)));
    m_axisX->setTickCount(6);  // 减少刻度数量，避免标签重叠
    m_axisX->setVisible(true);
    m_axisX->setLabelsVisible(true);
    m_axisX->setLabelsColor(QColor(Palette::TXT_AXIS));
    m_axisX->setLabelsFont(QFont("Microsoft YaHei", 9, QFont::Normal));  // 使用更清晰的中文字体
    m_axisX->setLabelsAngle(0);            // 水平显示
    m_axisX->setGridLineColor(QColor(Palette::GRID_LINE));
    m_axisX->setGridLineVisible(true);
    m_axisX->setMinorGridLineVisible(false);
    m_axisX->setShadesVisible(false);      // 禁用额外背景区域
    m_axisX->setLineVisible(true);         // 确保轴线可见

    QPen axisPen{QColor(Palette::TXT_AXIS)};
    axisPen.setWidth(1);
    m_axisX->setLinePen(axisPen);
    m_chart->addAxis(m_axisX, Qt::AlignBottom);

    // ── Y轴 ────────────────────────────────────────────────────
    m_axisY = new QValueAxis();
    m_axisY->setLabelsVisible(true);
    m_axisY->setLabelsColor(QColor(Palette::TXT_AXIS));
    m_axisY->setLabelsFont(QFont("Arial", 10, QFont::Normal));
    m_axisY->setTitleVisible(true);
    m_axisY->setTitleText("温度 (°C)");  // 默认标题
    m_axisY->setTitleFont(QFont("Microsoft YaHei", 10, QFont::Bold));
    m_axisY->setTitleBrush(QBrush(QColor(Palette::TXT_AXIS)));
    m_axisY->setGridLineColor(QColor(Palette::GRID_LINE));
    m_axisY->setGridLineVisible(true);
    m_axisY->setMinorGridLineVisible(false);
    m_axisY->setTickCount(6);
    m_axisY->setLinePen(axisPen);

    SensorConfig cfg = sensorConfigs()[Temperature];
    m_axisY->setRange(cfg.minRange, cfg.maxRange);
    m_axisY->setLabelFormat(QString("%.%1f").arg(cfg.decimals));
    m_axisY->setTitleText(cfg.name + " (" + cfg.unit + ")");
    m_chart->addAxis(m_axisY, Qt::AlignLeft);

    m_chartView->setChart(m_chart);

    // 初始化十字准线
    m_crosshairH = new QGraphicsLineItem(m_chart);
    m_crosshairV = new QGraphicsLineItem(m_chart);
    QPen crossPen{QColor(0, 0, 0, 150)};
    crossPen.setWidth(1);
    crossPen.setStyle(Qt::DashLine);
    m_crosshairH->setPen(crossPen);
    m_crosshairV->setPen(crossPen);
    m_crosshairH->setZValue(10);
    m_crosshairV->setZValue(10);
    m_crosshairH->hide();
    m_crosshairV->hide();

    // 初始化tooltip背景
    m_tooltipBG = new QGraphicsRectItem(m_chart);
    m_tooltipBG->setBrush(QBrush(QColor(255, 255, 255, 220)));
    m_tooltipBG->setPen(QPen(QColor(Palette::BORDER_FOCUS)));
    m_tooltipBG->setZValue(11);
    m_tooltipBG->hide();

    // 初始化tooltip文本
    m_tooltipText = new QGraphicsTextItem(m_chart);
    m_tooltipText->setFont(QFont("Microsoft YaHei", 9));
    m_tooltipText->setDefaultTextColor(QColor(Palette::TXT_PRIMARY));
    m_tooltipText->setZValue(12);
    m_tooltipText->hide();

    // 启用鼠标跟踪
    m_chartView->setMouseTracking(true);
    m_chartView->viewport()->installEventFilter(this);
    // 安装图例事件过滤器（用于点击图例标记切换曲线可见性）
    m_chart->legend()->installEventFilter(this);
}

// ─────────────────────────────────────────────────────────────────
// sensorConfigs — 曲线颜色换为与嫩绿主题协调的暖色/冷色系
// ─────────────────────────────────────────────────────────────────
QMap<ChartWidget::SensorType, ChartWidget::SensorConfig> ChartWidget::sensorConfigs()
{
    static QMap<SensorType, SensorConfig> configs = {
        { Temperature, {"温度",     "°C",    "#e74c3c",  -10.0f,  60.0f,   1} },  // 红
        { Humidity,    {"湿度",     "%RH",   "#2980b9",    0.0f, 100.0f,   1} },  // 蓝
        { Pressure,    {"大气压",   "hPa",   "#27ae60",  980.0f, 1050.0f,  1} },  // 绿
        { CO2,         {"CO2浓度", "ppm",   "#8e44ad",    0.0f, 2000.0f,  0} },  // 紫
        { Smoke,       {"烟雾颗粒", "μg/m³","#e67e22",    0.0f, 1000.0f,  0} },  // 橙
        { Gas,         {"可燃气体", "ppm",   "#c0392b",    0.0f, 1000.0f,  0} },  // 深红
        { Light,       {"光照强度", "Lux",   "#f39c12",    0.0f, 10000.0f, 0} }   // 黄
    };
    return configs;
}

ChartWidget::SensorConfig ChartWidget::config(SensorType type) const
{
    return sensorConfigs().value(type, sensorConfigs()[Temperature]);
}

// ─────────────────────────────────────────────────────────────────
// 传感器选择变化
// ─────────────────────────────────────────────────────────────────
void ChartWidget::onSensorSelectionChanged()
{
    if (m_sensorModel->rowCount() == 0) return;
    
    QStandardItem *selectAllItem = m_sensorModel->item(0);  // "全选"在第0行
    
    // 检查"全选"项是否被选中
    bool selectAllChecked = (selectAllItem->data(Qt::CheckStateRole).toInt() == Qt::Checked);
    
    // 如果"全选"被选中，则选中所有传感器
    if (selectAllChecked) {
        for (int i = 1; i < m_sensorModel->rowCount(); i++) {
            m_sensorModel->item(i)->setData(Qt::Checked, Qt::CheckStateRole);
        }
    }
    
    // 检查是否所有传感器都被选中
    bool allChecked = true;
    for (int i = 1; i < m_sensorModel->rowCount(); i++) {
        if (m_sensorModel->item(i)->data(Qt::CheckStateRole).toInt() != Qt::Checked) {
            allChecked = false;
            break;
        }
    }
    
    // 同步"全选"状态
    if (allChecked && selectAllItem->data(Qt::CheckStateRole).toInt() != Qt::Checked) {
        selectAllItem->setData(Qt::Checked, Qt::CheckStateRole);
    } else if (!allChecked && selectAllItem->data(Qt::CheckStateRole).toInt() == Qt::Checked) {
        // 如果"全选"是选中状态但有不选中的传感器，取消"全选"
        selectAllItem->setData(Qt::Unchecked, Qt::CheckStateRole);
    }
    
    // 更新选中的传感器类型（跳过"全选"项）
    m_selectedTypes.clear();
    for (int i = 1; i < m_sensorModel->rowCount(); i++) {
        QStandardItem *it = m_sensorModel->item(i);
        if (it->data(Qt::CheckStateRole).toInt() == Qt::Checked)
            m_selectedTypes.append(static_cast<SensorType>(it->data(Qt::UserRole).toInt()));
    }
    updateSensorComboText();
    if (!m_selectedTypes.isEmpty())
        updateSeries();
}

QList<ChartWidget::SensorType> ChartWidget::selectedSensors() const
{
    return m_selectedTypes;
}

void ChartWidget::onDateChanged()
{
    QDateTime startDt = m_startDateTimeEdit->dateTime();
    QDateTime endDt = m_endDateTimeEdit->dateTime();
    
    // 如果开始时间晚于结束时间，自动调整结束时间（开始时间+1小时）
    if (startDt >= endDt) {
        m_endDateTimeEdit->setDateTime(startDt.addSecs(3600));
    }
    
    qDebug() << "[ChartWidget] 开始时间:" << startDt.toString("yyyy-MM-dd HH:mm:ss")
             << "结束时间:" << m_endDateTimeEdit->dateTime().toString("yyyy-MM-dd HH:mm:ss");
}

void ChartWidget::onQueryClicked()
{
    // 获取开始和结束时间
    QDateTime startDt = m_startDateTimeEdit->dateTime();
    QDateTime endDt = m_endDateTimeEdit->dateTime();
    
    // 确保开始时间早于结束时间
    if (startDt >= endDt) {
        // 如果开始时间晚于或等于结束时间，自动调整结束时间
        endDt = startDt.addSecs(3600);  // 默认查询1小时
        m_endDateTimeEdit->setDateTime(endDt);
    }
    
    // 发射查询信号（使用开始时间，保持兼容性）
    emit queryRequested(startDt);
    
    // 更新X轴范围以显示选择的时间段
    m_axisX->setRange(startDt, endDt);
    m_origXMin = startDt;
    m_origXMax = endDt;
}

// ─────────────────────────────────────────────────────────────────
// 缩放控制
// ─────────────────────────────────────────────────────────────────
void ChartWidget::onResetZoom()
{
    if (m_origXMin.isValid() && m_origXMax.isValid())
        m_axisX->setRange(m_origXMin, m_origXMax);
    m_axisY->setRange(m_origYMin, m_origYMax);
    updateXAxisFormat();
}

// X 轴缩放：以当前范围中点为锚点
void ChartWidget::onXZoomIn()
{
    qint64 minMs   = m_axisX->min().toMSecsSinceEpoch();
    qint64 maxMs   = m_axisX->max().toMSecsSinceEpoch();
    qint64 pivot   = (minMs + maxMs) / 2;
    qint64 newMin  = static_cast<qint64>(pivot + (minMs - pivot) * 0.7);
    qint64 newMax  = static_cast<qint64>(pivot + (maxMs - pivot) * 0.7);
    if (newMax > newMin + 5000) {
        m_axisX->setRange(QDateTime::fromMSecsSinceEpoch(newMin),
                          QDateTime::fromMSecsSinceEpoch(newMax));
        updateXAxisFormat();
    }
}
void ChartWidget::onXZoomOut()
{
    qint64 minMs  = m_axisX->min().toMSecsSinceEpoch();
    qint64 maxMs  = m_axisX->max().toMSecsSinceEpoch();
    qint64 pivot  = (minMs + maxMs) / 2;
    qint64 newMin = static_cast<qint64>(pivot + (minMs - pivot) / 0.7);
    qint64 newMax = static_cast<qint64>(pivot + (maxMs - pivot) / 0.7);
    m_axisX->setRange(QDateTime::fromMSecsSinceEpoch(newMin),
                      QDateTime::fromMSecsSinceEpoch(newMax));
    updateXAxisFormat();
}

// Y 轴缩放：以当前范围中点为锚点
void ChartWidget::onYZoomIn()
{
    double minV  = m_axisY->min(), maxV = m_axisY->max();
    double pivot = (minV + maxV) / 2.0;
    m_axisY->setRange(pivot + (minV - pivot) * 0.7,
                      pivot + (maxV - pivot) * 0.7);
}
void ChartWidget::onYZoomOut()
{
    double minV  = m_axisY->min(), maxV = m_axisY->max();
    double pivot = (minV + maxV) / 2.0;
    m_axisY->setRange(pivot + (minV - pivot) / 0.7,
                      pivot + (maxV - pivot) / 0.7);
}

// ─────────────────────────────────────────────────────────────────
// queryDate / setNetworkTime
// ─────────────────────────────────────────────────────────────────
void ChartWidget::queryDate(const QDateTime &datetime)
{
    showLoading(QString("正在查询 %1 的数据...")
                .arg(datetime.toString("yyyy-MM-dd HH:mm:ss")));
    QTimer::singleShot(2000, this, [this]() { hideLoading(); });
}

void ChartWidget::setNetworkTime(const QDateTime &networkTime)
{
    m_networkTime = networkTime;
    if (networkTime.isValid()) {
        // 设置开始时间的最小值为网络时间
        m_startDateTimeEdit->setMinimumDateTime(networkTime);
        m_endDateTimeEdit->setMinimumDateTime(networkTime);
        
        // 设置最大时间为网络时间+24小时
        QDateTime maxDt = networkTime.addSecs(24 * 3600);
        m_startDateTimeEdit->setMaximumDateTime(maxDt);
        m_endDateTimeEdit->setMaximumDateTime(maxDt);
        
        // 如果当前开始时间超出范围，调整它
        QDateTime curStart = m_startDateTimeEdit->dateTime();
        if (curStart < networkTime) {
            m_startDateTimeEdit->setDateTime(networkTime);
        }
        if (curStart > maxDt) {
            m_startDateTimeEdit->setDateTime(maxDt.addSecs(-3600));  // 设置为最大时间前1小时
        }
        
        // 确保结束时间有效
        QDateTime curEnd = m_endDateTimeEdit->dateTime();
        if (curEnd < m_startDateTimeEdit->dateTime()) {
            m_endDateTimeEdit->setDateTime(m_startDateTimeEdit->dateTime().addSecs(3600));
        }
        if (curEnd > maxDt) {
            m_endDateTimeEdit->setDateTime(maxDt);
        }
    } else {
        // 网络时间无效时，允许大范围选择
        m_startDateTimeEdit->setMinimumDateTime(QDateTime(QDate(2000, 1, 1), QTime(0, 0)));
        m_startDateTimeEdit->setMaximumDateTime(QDateTime(QDate(2100, 12, 31), QTime(23, 59)));
        m_endDateTimeEdit->setMinimumDateTime(QDateTime(QDate(2000, 1, 1), QTime(0, 0)));
        m_endDateTimeEdit->setMaximumDateTime(QDateTime(QDate(2100, 12, 31), QTime(23, 59)));
    }
}

// ─────────────────────────────────────────────────────────────────
// updateSeries — 核心绘图逻辑
// ─────────────────────────────────────────────────────────────────
void ChartWidget::updateSeries()
{
    // 清除旧曲线
    for (auto *s : m_seriesMap) { m_chart->removeSeries(s); delete s; }
    m_seriesMap.clear();

    QList<SensorType> types = selectedSensors();
    if (types.isEmpty()) {
        m_chart->setTitle("请选择至少一个传感器");
        return;
    }

    // 创建曲线 - 优化样式
    for (SensorType type : types) {
        SensorConfig cfg = sensorConfigs().value(type);
        auto *series = new QLineSeries();
        
        // 优化曲线样式
        QPen pen{QColor(cfg.color)};
        pen.setWidth(2);  // 曲线粗细
        pen.setCapStyle(Qt::RoundCap);
        pen.setJoinStyle(Qt::RoundJoin);
        series->setPen(pen);
        
        // 设置曲线名称（用于图例）
        series->setName(cfg.name);
        
        // 启用抗锯齿
        series->setUseOpenGL(true);  // 使用 OpenGL 加速渲染
        
        // 设置数据点属性
        series->setPointsVisible(false);  // 默认不显示数据点，避免过多数据时卡顿
        series->setPointLabelsVisible(false);  // 默认不显示数据点标签
        
        m_seriesMap[type] = series;
        m_chart->addSeries(series);
        series->attachAxis(m_axisX);
        series->attachAxis(m_axisY);
    }

    // 合并数据
    QList<QPair<QDateTime, SensorData>> allData;
    allData.append(m_historyData);
    allData.append(m_realtimeData);

    if (allData.isEmpty()) {
        m_chart->setTitle("历史曲线");
        m_chart->setTitleFont(QFont("Microsoft YaHei", 12, QFont::Bold));
        m_chart->setTitleBrush(QBrush(QColor(Palette::TXT_TITLE)));
        SensorConfig cfg = sensorConfigs().value(types.first());
        m_axisY->setRange(cfg.minRange, cfg.maxRange);
        m_axisY->setTitleText(cfg.name + " (" + cfg.unit + ")");
        m_origYMin = cfg.minRange; m_origYMax = cfg.maxRange;
        return;
    }

    // 去重
    QMap<qint64, SensorData> uniqueMap;
    for (auto &pair : allData)
        uniqueMap[pair.first.toMSecsSinceEpoch()] = pair.second;

    QList<qint64> keys = uniqueMap.keys();
    std::sort(keys.begin(), keys.end());

    float gMin = 1e9f, gMax = -1e9f;
    QList<qint64> timestamps;

    for (qint64 key : keys) {
        QDateTime dt = QDateTime::fromMSecsSinceEpoch(key);
        if (!dt.isValid()) continue;
        SensorData sd = uniqueMap[key];

        for (SensorType type : types) {
            float v = 0.0f;
            switch (type) {
            case Temperature: v = sd.temperature; break;
            case Humidity:    v = sd.humidity;    break;
            case Pressure:    v = sd.pressure;    break;
            case CO2:         v = sd.co2;         break;
            case Smoke:       v = sd.smoke;       break;
            case Gas:         v = sd.gas;         break;
            case Light:       v = sd.light;       break;
            }
            if (std::isnan(v) || std::isinf(v) || v < -10000.f || v > 100000.f) continue;
            qint64 ms = dt.toMSecsSinceEpoch();
            if (ms <= 0) continue;
            if (m_seriesMap.contains(type)) m_seriesMap[type]->append(ms, v);
            if (v < gMin) gMin = v;
            if (v > gMax) gMax = v;
        }
        timestamps.append(key);
    }

    // 检查有效数据
    bool hasData = false;
    for (auto *s : m_seriesMap) { if (s->count() > 0) { hasData = true; break; } }

    if (!hasData) {
        m_chart->setTitleFont(QFont("Microsoft YaHei", 12, QFont::Bold));
        m_chart->setTitleBrush(QBrush(QColor(Palette::TXT_TITLE)));
        SensorConfig cfg = sensorConfigs().value(types.first());
        m_axisY->setRange(cfg.minRange, cfg.maxRange);
        m_axisY->setTitleText(cfg.name + " (" + cfg.unit + ")");
        m_origYMin = cfg.minRange; m_origYMax = cfg.maxRange;
        return;
    }

    // Y轴范围（10%余量）
    float range = std::max(gMax - gMin, 1.0f);
    float margin = range * 0.12f;
    double yMin = gMin - margin, yMax = gMax + margin;
    m_axisY->setRange(yMin, yMax);
    m_origYMin = yMin; m_origYMax = yMax;
    {
        SensorConfig cfg = sensorConfigs().value(types.first());
        m_axisY->setTitleText(cfg.name + " (" + cfg.unit + ")");
        m_axisY->setLabelFormat(QString("%.%1f").arg(cfg.decimals));
    }

    // X轴范围（两端留边距）
    if (!timestamps.isEmpty()) {
        QDateTime first = QDateTime::fromMSecsSinceEpoch(timestamps.first());
        QDateTime last  = QDateTime::fromMSecsSinceEpoch(timestamps.last());
        if (first.isValid() && last.isValid() && first <= last) {
            qint64 diff = first.secsTo(last);
            QDateTime xMin, xMax;
            if (diff <= 0) {
                xMin = last.addSecs(-3600); xMax = last.addSecs(60);
            } else if (diff < 3600) {
                xMin = first.addSecs(-120); xMax = last.addSecs(120);
            } else {
                xMin = first.addSecs(-60);  xMax = last.addSecs(60);
            }
            m_axisX->setRange(xMin, xMax);
            m_origXMin = xMin; m_origXMax = xMax;
        } else {
            // 时间无效时，使用当前时间
            QDateTime now = QDateTime::currentDateTime();
            m_axisX->setRange(now.addSecs(-3600), now);
            m_origXMin = now.addSecs(-3600); m_origXMax = now;
        }
    } else {
        // 没有数据时，也设置默认的X轴范围，确保轴能显示
        QDateTime now = QDateTime::currentDateTime();
        m_axisX->setRange(now.addSecs(-3600), now);
        m_origXMin = now.addSecs(-3600);
        m_origXMax = now;
    }

    // 根据时间范围自动调整 X 轴格式
    updateXAxisFormat();

    // 图表标题
    int total = 0;
    for (auto *s : m_seriesMap) total += s->count();
    m_chart->setTitleFont(QFont("Microsoft YaHei", 12, QFont::Bold));
    m_chart->setTitleBrush(QBrush(QColor(Palette::TXT_TITLE)));
}

// ─────────────────────────────────────────────────────────────────
// appendData / loadHistory / clearData
// ─────────────────────────────────────────────────────────────────
void ChartWidget::appendData(const SensorData &data)
{
    m_realtimeData.append({QDateTime::currentDateTime(), data});
    if (m_realtimeData.size() > 2000)
        m_realtimeData = m_realtimeData.mid(m_realtimeData.size() - 2000);
    updateSeries();
}

void ChartWidget::loadHistory(const QList<QPair<QDateTime, SensorData>> &data)
{
    m_historyData = data;
    updateSeries();
}

void ChartWidget::clearData()
{
    m_historyData.clear();
    m_realtimeData.clear();
    for (auto *s : m_seriesMap) { m_chart->removeSeries(s); delete s; }
    m_seriesMap.clear();
}

// ─────────────────────────────────────────────────────────────────
// showLoading / hideLoading / resizeEvent
// ─────────────────────────────────────────────────────────────────
void ChartWidget::showLoading(const QString &message)
{
    if (!m_loadingLabel) {
        m_loadingLabel = new QLabel(this);
        m_loadingLabel->setAlignment(Qt::AlignCenter);
        m_loadingLabel->setStyleSheet(
            "QLabel {"
            "  background: rgba(240,250,244,210);"
            "  color: " + Palette::TXT_LABEL + ";"
            "  font-size: 15px; font-weight: bold;"
            "  border-radius: 10px; padding: 20px;"
            "}"
        );
        m_loadingLabel->setWordWrap(true);
    }
    m_loadingLabel->setText(message);
    m_loadingLabel->raise();
    m_loadingLabel->show();
    m_loadingLabel->setGeometry(0, 0, width(), height());
}

void ChartWidget::hideLoading()
{
    if (m_loadingLabel) m_loadingLabel->hide();
}

void ChartWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (m_loadingLabel && m_loadingLabel->isVisible())
        m_loadingLabel->setGeometry(0, 0, width(), height());
}

// ─────────────────────────────────────────────────────────────────
// 事件过滤器 - 处理 chartView 和图例的鼠标事件
// ─────────────────────────────────────────────────────────────────
bool ChartWidget::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == m_chartView->viewport()) {
        if (event->type() == QEvent::MouseMove) {
            QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);
            showTooltip(mouseEvent->pos());
            return true;
        } else if (event->type() == QEvent::Leave) {
            // 鼠标离开 chartView，隐藏十字准线和 tooltip
            m_crosshairH->hide();
            m_crosshairV->hide();
            m_tooltipBG->hide();
            m_tooltipText->hide();
            m_tooltipVisible = false;
            return true;
        }
    }
    
    // 处理图例标记点击（Qt 5中没有marker->rect()，使用位置估算）
    if (event->type() == QEvent::MouseButtonPress) {
        QMouseEvent *mouseEvent = static_cast<QMouseEvent*>(event);
        QLegend *legend = qobject_cast<QLegend*>(obj);
        if (legend && legend->markers().count() > 0) {
            // 检查点击是否在图例区域内
            QPointF clickPos = legend->mapToScene(mouseEvent->pos());
            QRectF legendRect = legend->geometry();
            if (legendRect.contains(legend->mapFromScene(clickPos))) {
                // 获取图例内所有标记
                QList<QLegendMarker*> markers = legend->markers();
                if (markers.isEmpty()) return false;
                
                // 根据图例对齐方式计算点击位置对应的标记索引
                int markerIndex = -1;
                if (legend->alignment() == Qt::AlignTop || legend->alignment() == Qt::AlignBottom) {
                    // 水平布局：按列计算
                    int markerCount = markers.count();
                    int markerWidth = legendRect.width() / qMax(markerCount, 1);
                    markerIndex = mouseEvent->pos().x() / markerWidth;
                } else {
                    // 垂直布局：按行计算
                    int markerCount = markers.count();
                    int markerHeight = legendRect.height() / qMax(markerCount, 1);
                    markerIndex = mouseEvent->pos().y() / markerHeight;
                }
                
                // 确保索引有效
                if (markerIndex >= 0 && markerIndex < markers.count()) {
                    QLegendMarker *marker = markers[markerIndex];
                    if (marker && marker->series()) {
                        // 切换曲线可见性
                        marker->series()->setVisible(!marker->series()->isVisible());
                        
                        // 如果曲线隐藏，图例标记显示为灰色
                        if (!marker->series()->isVisible()) {
                            marker->setBrush(QBrush(QColor(200, 200, 200)));
                            marker->setLabelBrush(QBrush(QColor(200, 200, 200)));
                        } else {
                            marker->setBrush(QBrush(Qt::NoBrush));
                            marker->setLabelBrush(QBrush(QColor(Palette::TXT_PRIMARY)));
                        }
                        return true;
                    }
                }
            }
        }
    }
    
    return QWidget::eventFilter(obj, event);
}

// ─────────────────────────────────────────────────────────────────
// 显示 tooltip
// ─────────────────────────────────────────────────────────────────
void ChartWidget::showTooltip(const QPoint &pos)
{
    if (!m_chart || m_seriesMap.isEmpty()) return;

    // 将鼠标位置转换为图表坐标
    QPointF chartPos = m_chart->mapToValue(m_chartView->mapToScene(pos));
    
    // 更新十字准线
    QRectF plotArea = m_chart->plotArea();
    m_crosshairH->setLine(plotArea.left(), pos.y(), plotArea.right(), pos.y());
    m_crosshairV->setLine(pos.x(), plotArea.top(), pos.x(), plotArea.bottom());
    m_crosshairH->show();
    m_crosshairV->show();

    // 查找最近的数据点
    QString tooltipText;
    double minDist = 1e9;
    QPointF closestPoint;
    SensorType closestType;
    bool found = false;

    for (auto it = m_seriesMap.begin(); it != m_seriesMap.end(); ++it) {
        QLineSeries *series = it.value();
        for (int i = 0; i < series->count(); i++) {
            QPointF point = series->at(i);
            double dist = qAbs(point.x() - chartPos.x());
            if (dist < minDist) {
                minDist = dist;
                closestPoint = point;
                closestType = it.key();
                found = true;
            }
        }
    }

    if (!found) {
        m_tooltipBG->hide();
        m_tooltipText->hide();
        m_tooltipVisible = false;
        return;
    }

    // 构建 tooltip 文本
    QDateTime dt = QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(closestPoint.x()));
    SensorConfig cfg = sensorConfigs().value(closestType);
    
    tooltipText = QString("<table>"
                         "<tr><td><b>时间:</b></td><td>%1</td></tr>"
                         "<tr><td><b>%2:</b></td><td style='color:%3'><b>%4 %5</b></td></tr>"
                         "</table>")
                    .arg(dt.toString("MM-dd HH:mm:ss"))
                    .arg(cfg.name)
                    .arg(cfg.color)
                    .arg(QString::number(closestPoint.y(), 'f', cfg.decimals))
                    .arg(cfg.unit);

    // 如果有多个传感器，显示所有传感器在该时间点的值
    if (m_selectedTypes.size() > 1) {
        tooltipText = QString("<b>时间: %1</b><br>").arg(dt.toString("MM-dd HH:mm:ss"));
        for (SensorType type : m_selectedTypes) {
            if (!m_seriesMap.contains(type)) continue;
            QLineSeries *series = m_seriesMap[type];
            SensorConfig cfg2 = sensorConfigs().value(type);
            
            // 查找最接近的数据点
            double minDist2 = 1e9;
            double value = 0;
            for (int i = 0; i < series->count(); i++) {
                QPointF point = series->at(i);
                double dist = qAbs(point.x() - closestPoint.x());
                if (dist < minDist2) {
                    minDist2 = dist;
                    value = point.y();
                }
            }
            
            tooltipText += QString("%1: <span style='color:%2'><b>%3 %4</b></span><br>")
                              .arg(cfg2.name)
                              .arg(cfg2.color)
                              .arg(QString::number(value, 'f', cfg2.decimals))
                              .arg(cfg2.unit);
        }
    }

    m_tooltipText->setHtml(tooltipText);
    
    // 计算 tooltip 位置
    QPoint tooltipPos = pos + QPoint(15, 15);
    if (tooltipPos.x() + 150 > plotArea.right()) {
        tooltipPos.setX(pos.x() - 150);
    }
    if (tooltipPos.y() + 60 > plotArea.bottom()) {
        tooltipPos.setY(pos.y() - 60);
    }
    
    // 确保 tooltip 在图表区域内
    tooltipPos.setX(qMax(static_cast<int>(plotArea.left()), tooltipPos.x()));
    tooltipPos.setY(qMax(static_cast<int>(plotArea.top()), tooltipPos.y()));
    
    QPointF scenePos = m_chartView->mapToScene(tooltipPos);
    m_tooltipText->setPos(scenePos);
    
    // 设置 tooltip 背景
    QRectF textRect = m_tooltipText->boundingRect();
    m_tooltipBG->setRect(textRect.adjusted(-5, -5, 5, 5));
    m_tooltipBG->setPos(scenePos - QPointF(5, 5));
    
    m_tooltipBG->show();
    m_tooltipText->show();
    m_tooltipVisible = true;
}

// ─────────────────────────────────────────────────────────────────
// 鼠标移动事件
// ─────────────────────────────────────────────────────────────────
void ChartWidget::mouseMoveEvent(QMouseEvent *event)
{
    QWidget::mouseMoveEvent(event);
}

// ─────────────────────────────────────────────────────────────────
// 鼠标离开事件
// ─────────────────────────────────────────────────────────────────
void ChartWidget::leaveEvent(QEvent *event)
{
    QWidget::leaveEvent(event);
    m_crosshairH->hide();
    m_crosshairV->hide();
    m_tooltipBG->hide();
    m_tooltipText->hide();
    m_tooltipVisible = false;
}

// ─────────────────────────────────────────────────────────────────
// 更新 X 轴格式 - 根据时间范围自动调整
// ─────────────────────────────────────────────────────────────────
void ChartWidget::updateXAxisFormat()
{
    if (!m_axisX) return;
    
    QDateTime min = m_axisX->min();
    QDateTime max = m_axisX->max();
    
    if (!min.isValid() || !max.isValid()) return;
    
    qint64 diffMs = min.msecsTo(max);
    qint64 diffSec = diffMs / 1000;
    
    if (diffSec < 3600) {  // 小于1小时
        m_axisX->setFormat("HH:mm:ss");
        m_axisX->setTickCount(6);
    } else if (diffSec < 86400) {  // 小于1天
        m_axisX->setFormat("HH:mm");
        m_axisX->setTickCount(6);
    } else if (diffSec < 604800) {  // 小于1周
        m_axisX->setFormat("MM-dd HH:mm");
        m_axisX->setTickCount(5);
    } else {  // 大于1周
        m_axisX->setFormat("MM-dd");
        m_axisX->setTickCount(5);
    }
}
