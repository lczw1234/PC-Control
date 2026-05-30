#pragma once
#include <QObject>
#include <QDateTime>
#include <QDate>
#include <QMap>
#include <QString>
#include <QDir>
#include <QList>
#include <QPair>
#include <QTimer>
#include "deviceprotocol.h"

/*
 * SensorDataManager - 传感器历史数据管理
 *
 * 功能：
 * 1. 实时接收传感器数据，缓存到内存
 * 2. 每60秒自动将缓存数据追加写入CSV文件
 * 3. CSV 文件存储在 .pro 根目录的 data/ 文件夹下
 * 4. 文件名以日期命名：YYYY-MM-DD.csv
 * 5. 数据文件夹总大小上限 3GB，超过时自动清理最早的 1GB 数据
 * 6. WiFi 连接成功后自动从设备获取时间，后续数据时间戳使用设备时间
 *
 * 存储结构：
 *   数据目录: <pro根目录>/data/
 *   文件名:   2026-04-24.csv
 *   CSV表头:  timestamp,temperature,humidity,pressure,co2,gas,light
 *   CSV数据:  2026-04-24 21:30:00,25.3,60.1,1013.2,412.0,280.0
 */

class SensorDataManager : public QObject
{
    Q_OBJECT
public:
    explicit SensorDataManager(QObject *parent = nullptr);

    // 设置数据目录路径（默认为 <appDir>/data/）
    void setDataDir(const QString &path);

    // 添加一条传感器数据（使用网络时间或本地时间）
    void addData(const SensorData &data);

    // 获取指定天数的历史数据（默认3天）
    QList<QPair<QDateTime, SensorData>> getHistoryData(int days = 3) const;

    // 获取指定时间之前的历史数据（用于点击历史数据时只显示点击前的数据）
    QList<QPair<QDateTime, SensorData>> getHistoryDataBefore(const QDateTime &beforeTime, int days = 3) const;

    // 获取指定日期的历史数据（用于日期选择器查询）
    QList<QPair<QDateTime, SensorData>> getHistoryDataByDate(const QDate &date) const;

    // 获取指定日期、指定时间之前的历史数据（精确查询）
    QList<QPair<QDateTime, SensorData>> getHistoryDataByDateBefore(const QDate &date, const QDateTime &beforeTime) const;

    // 强制将缓存刷入文件
    void flush();

    // 手动触发容量检查和清理
    void checkAndClean();

    // 获取数据目录路径
    QString dataDir() const;

    // 获取数据目录总大小（字节）
    qint64 dataDirSize() const;

    // 获取格式化的数据目录大小
    QString dataDirSizeFormatted() const;

    // 设备时间是否已同步
    bool isTimeSynced() const;

    // 获取当前应使用的时间
    QDateTime currentTime() const;

    // 从设备同步时间（通过 TCP 协议获取）
    void syncTimeFromDevice(const QDateTime &deviceTime);

signals:
    // 数据已保存到文件
    void dataSaved(const QString &filePath);
    // 数据已清理（清理了多少字节）
    void dataCleaned(qint64 bytesFreed);
    // 设备时间同步成功
    void deviceTimeSynced(const QDateTime &deviceTime);

private:
    // 定时将缓存写入文件
    void startFlushTimer();
    // 实际写入文件
    bool writeToFile(const QString &dateStr);
    // 加载单日CSV数据
    void loadDayData(const QString &dateStr,
                     QList<QPair<QDateTime, SensorData>> &result) const;
    // 加载单日CSV数据（只加载指定时间之前的数据）
    void loadDayDataBefore(const QString &dateStr,
                     QList<QPair<QDateTime, SensorData>> &result,
                     const QDateTime &beforeTime) const;
    // 确保数据目录存在
    void ensureDataDir();
    // 检查目录大小，超过限制则清理
    bool checkSizeAndClean();
    // 递归计算目录大小
    qint64 calculateDirSize() const;
    // 按日期清理最早的数据文件，直到释放足够空间
    qint64 cleanOldestFiles(qint64 targetFreeBytes);
    // 格式化字节大小为人类可读
    static QString formatSize(qint64 bytes);

    // 缓存队列：时间戳 → 传感器数据
    QList<QPair<QDateTime, SensorData>> m_cache;
    QTimer *m_flushTimer;

    QString m_dataPath;

    // 时间同步相关
    qint64      m_timeOffsetMs;      // 设备时间 - 本地时间 的偏移量(ms)
    bool        m_timeSynced;

    // 容量限制
    static const int   FLUSH_INTERVAL_SEC = 30;       // 30秒刷盘一次
    static const qint64 MAX_DIR_SIZE        = 3LL * 1024 * 1024 * 1024;  // 3GB
    static const qint64 CLEAN_TARGET        = 1LL * 1024 * 1024 * 1024;  // 超限时清理1GB
};
