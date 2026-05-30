#include "sensordatamanager.h"

#include <QTimer>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QFileInfoList>
#include <QFileInfo>
#include <QCoreApplication>
#include <QDebug>
#include <algorithm>
#include <cmath>  // for std::isnan, std::isinf

// ─────────────────────────────────────────────────────────────────
//  构造 & 初始化
// ─────────────────────────────────────────────────────────────────
SensorDataManager::SensorDataManager(QObject *parent)
    : QObject(parent)
    , m_timeOffsetMs(0)
    , m_timeSynced(false)
{
    ensureDataDir();
    startFlushTimer();
    // 启动时检查容量
    checkSizeAndClean();
}

void SensorDataManager::setDataDir(const QString &path)
{
    m_dataPath = path;
    ensureDataDir();
}

void SensorDataManager::ensureDataDir()
{
    if (m_dataPath.isEmpty()) {
        // 默认放在可执行文件同级 data/ 下
        m_dataPath = QCoreApplication::applicationDirPath() + "/data";
    }
    QDir dir(m_dataPath);
    if (!dir.exists()) {
        if (dir.mkpath(".")) {
            qDebug() << "[SensorDataManager] 创建数据目录:" << m_dataPath;
        } else {
            qWarning() << "[SensorDataManager] 无法创建数据目录:" << m_dataPath;
        }
    }
}

// ─────────────────────────────────────────────────────────────────
//  定时刷盘
// ─────────────────────────────────────────────────────────────────
void SensorDataManager::startFlushTimer()
{
    m_flushTimer = new QTimer(this);
    m_flushTimer->setInterval(FLUSH_INTERVAL_SEC * 1000);
    connect(m_flushTimer, &QTimer::timeout, this, [this]() {
        if (!m_cache.isEmpty()) {
            QString today = currentTime().date().toString("yyyy-MM-dd");
            if (writeToFile(today)) {
                emit dataSaved(m_dataPath + "/" + today + ".csv");
                // 每次写入后检查容量
                checkSizeAndClean();
            }
        }
    });
    m_flushTimer->start();
}

// ─────────────────────────────────────────────────────────────────
//  设备时间同步（通过 TCP 协议从 WiFi 模块获取）
// ─────────────────────────────────────────────────────────────────
void SensorDataManager::syncTimeFromDevice(const QDateTime &deviceTime)
{
    if (!deviceTime.isValid()) {
        qWarning() << "[SensorDataManager] 收到无效的设备时间，忽略";
        return;
    }

    QDateTime localNow = QDateTime::currentDateTime();
    m_timeOffsetMs = localNow.msecsTo(deviceTime);
    m_timeSynced = true;

    qDebug() << "[SensorDataManager] 设备时间同步成功:"
             << "设备时间=" << deviceTime.toString("yyyy-MM-dd HH:mm:ss")
             << "本地时间=" << localNow.toString("yyyy-MM-dd HH:mm:ss")
             << "偏移量=" << m_timeOffsetMs << "ms";
    emit deviceTimeSynced(deviceTime);
}

// ─────────────────────────────────────────────────────────────────
//  时间获取
// ─────────────────────────────────────────────────────────────────
QDateTime SensorDataManager::currentTime() const
{
    if (m_timeSynced) {
        // 基于同步时的偏移量计算当前设备时间
        return QDateTime::currentDateTime().addMSecs(m_timeOffsetMs);
    }
    return QDateTime::currentDateTime();
}

bool SensorDataManager::isTimeSynced() const
{
    return m_timeSynced;
}

// ─────────────────────────────────────────────────────────────────
//  数据添加
// ─────────────────────────────────────────────────────────────────
void SensorDataManager::addData(const SensorData &data)
{
    QDateTime ts = currentTime();
    m_cache.append(qMakePair(ts, data));
}

// ─────────────────────────────────────────────────────────────────
//  文件写入
// ─────────────────────────────────────────────────────────────────
bool SensorDataManager::writeToFile(const QString &dateStr)
{
    if (m_cache.isEmpty()) return false;

    QString filePath = m_dataPath + "/" + dateStr + ".csv";
    QFile file(filePath);

    // 追加模式写入（如果文件不存在则先写表头）
    bool needHeader = !file.exists();

    if (!file.open(QIODevice::Append | QIODevice::Text)) {
        qDebug() << "[SensorDataManager] 无法打开文件:" << filePath;
        return false;
    }

    QTextStream out(&file);
    out.setCodec("UTF-8");

    if (needHeader) {
        out << "timestamp,temperature,humidity,pressure,co2,gas,light,buzzer,led1,led2,relay1,relay2,relay3,relay4\n";
    }

    // 按 dateStr 过滤只写当天的数据
    for (const auto &pair : m_cache) {
        if (pair.first.date().toString("yyyy-MM-dd") == dateStr) {
            const QDateTime &dt = pair.first;
            const SensorData &sd = pair.second;
            out << dt.toString("yyyy-MM-dd HH:mm:ss") << ","
                << QString::number(sd.temperature, 'f', 1) << ","
                << QString::number(sd.humidity, 'f', 1) << ","
                << QString::number(sd.pressure, 'f', 1) << ","
                << QString::number(sd.co2, 'f', 1) << ","
                << QString::number(sd.gas, 'f', 1) << ","
                << QString::number(sd.light, 'f', 1) << ","
                << (sd.buzzer ? "1" : "0") << ","
                << (sd.led[0] ? "1" : "0") << ","
                << (sd.led[1] ? "1" : "0") << ","
                << (sd.relay[0] ? "1" : "0") << ","
                << (sd.relay[1] ? "1" : "0") << ","
                << (sd.relay[2] ? "1" : "0") << ","
                << (sd.relay[3] ? "1" : "0") << "\n";
        }
    }

    file.close();

    int count = 0;
    for (const auto &pair : m_cache) {
        if (pair.first.date().toString("yyyy-MM-dd") == dateStr) {
            count++;
        }
    }
    // 只清除已写入的数据
    QMutableListIterator<QPair<QDateTime, SensorData>> it(m_cache);
    while (it.hasNext()) {
        if (it.next().first.date().toString("yyyy-MM-dd") == dateStr) {
            it.remove();
        }
    }

    qDebug() << "[SensorDataManager] 已保存" << count << "条数据到"
             << filePath << "(目录大小:" << formatSize(dataDirSize()) << ")";
    return true;
}

void SensorDataManager::flush()
{
    if (m_cache.isEmpty()) return;

    // 缓存中可能有跨天的数据，按日期分组写入
    QMap<QString, bool> datesWritten;
    for (const auto &pair : m_cache) {
        QString dateStr = pair.first.date().toString("yyyy-MM-dd");
        if (!datesWritten.contains(dateStr)) {
            writeToFile(dateStr);
            datesWritten[dateStr] = true;
        }
    }
}

// ─────────────────────────────────────────────────────────────────
//  历史数据加载
// ─────────────────────────────────────────────────────────────────
QList<QPair<QDateTime, SensorData>> SensorDataManager::getHistoryData(int days) const
{
    QList<QPair<QDateTime, SensorData>> result;

    // 使用设备同步时间（而非本地时间）来确定日期范围
    QDate today = currentTime().date();

    for (int i = 0; i < days; i++) {
        QDate date = today.addDays(-i);
        QString dateStr = date.toString("yyyy-MM-dd");
        loadDayData(dateStr, result);
    }

    // 按时间升序排列
    std::sort(result.begin(), result.end(),
              [](const QPair<QDateTime, SensorData> &a,
                 const QPair<QDateTime, SensorData> &b) {
                  return a.first < b.first;
              });

    return result;
}

void SensorDataManager::loadDayData(const QString &dateStr,
                                     QList<QPair<QDateTime, SensorData>> &result) const
{
    QString filePath = m_dataPath + "/" + dateStr + ".csv";
    QFile file(filePath);

    if (!file.exists() || !file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }

    QTextStream in(&file);
    in.setCodec("UTF-8");

    // 跳过表头
    if (!in.atEnd()) {
        in.readLine();
    }

    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.isEmpty()) continue;

        QStringList parts = line.split(',');
        // 严格检查：CSV格式应该是15个字段，
        // 但兼容旧格式的8个字段
        if (parts.size() < 8) {
            qWarning() << "[SensorDataManager] 跳过字段数不足的行:" << line;
            continue;
        }
        if (parts.size() > 15) {
            qWarning() << "[SensorDataManager] 跳过字段数过多的行:" << line;
            continue;
        }

        QDateTime dt = QDateTime::fromString(parts[0], "yyyy-MM-dd HH:mm:ss");
        if (!dt.isValid()) {
            qWarning() << "[SensorDataManager] 无效时间戳:" << parts[0];
            continue;
        }

        SensorData sd;
        // 安全转换，检查每个字段
        bool ok = false;
        sd.temperature = parts[1].toFloat(&ok);
        if (!ok || std::isnan(sd.temperature) || std::isinf(sd.temperature)) {
            qWarning() << "[SensorDataManager] 无效温度值:" << parts[1];
            continue;
        }
        sd.humidity = parts[2].toFloat(&ok);
        if (!ok || std::isnan(sd.humidity) || std::isinf(sd.humidity)) continue;
        sd.pressure = parts[3].toFloat(&ok);
        if (!ok || std::isnan(sd.pressure) || std::isinf(sd.pressure)) continue;
        sd.co2 = parts[4].toFloat(&ok);
        if (!ok || std::isnan(sd.co2) || std::isinf(sd.co2)) continue;


        sd.gas = parts[5].toFloat(&ok);
        if (!ok || std::isnan(sd.gas) || std::isinf(sd.gas)) continue;
        sd.light = parts[6].toFloat(&ok);
        if (!ok || std::isnan(sd.light) || std::isinf(sd.light)) continue;
        // 新格式可选字段
        if (parts.size() >= 11) {
            sd.buzzer = parts[7].toInt() != 0;
            sd.led[0]  = parts.size() > 8  && parts[8].toInt() != 0;
            sd.led[1]  = parts.size() > 9  && parts[9].toInt() != 0;
            sd.relay[0] = parts.size() > 10 && parts[10].toInt() != 0;
            sd.relay[1] = parts.size() > 11 && parts[11].toInt() != 0;
            sd.relay[2] = parts.size() > 12 && parts[12].toInt() != 0;
            sd.relay[3] = parts.size() > 13 && parts[13].toInt() != 0;
        }
        sd.valid = true;

        result.append(qMakePair(dt, sd));
    }

    file.close();
}

QList<QPair<QDateTime, SensorData>> SensorDataManager::getHistoryDataBefore(const QDateTime &beforeTime, int days) const
{
    // 参数检查：如果beforeTime无效，返回空列表
    if (!beforeTime.isValid()) {
        qWarning() << "[SensorDataManager] getHistoryDataBefore: beforeTime无效，返回空列表";
        return QList<QPair<QDateTime, SensorData>>();
    }

    QList<QPair<QDateTime, SensorData>> result;

    // 使用设备同步时间（而非本地时间）来确定日期范围
    QDate today = currentTime().date();

    for (int i = 0; i < days; i++) {
        QDate date = today.addDays(-i);
        QString dateStr = date.toString("yyyy-MM-dd");
        loadDayDataBefore(dateStr, result, beforeTime);
    }

    // 按时间升序排列
    std::sort(result.begin(), result.end(),
              [](const QPair<QDateTime, SensorData> &a,
                 const QPair<QDateTime, SensorData> &b) {
                  return a.first < b.first;
              });

    qDebug() << "[SensorDataManager] getHistoryDataBefore(" << beforeTime.toString("yyyy-MM-dd HH:mm:ss") << ") 返回" << result.size() << "条数据";

    return result;
}

void SensorDataManager::loadDayDataBefore(const QString &dateStr,
                     QList<QPair<QDateTime, SensorData>> &result,
                     const QDateTime &beforeTime) const
{
    QString filePath = m_dataPath + "/" + dateStr + ".csv";
    QFile file(filePath);

    if (!file.exists() || !file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }

    QTextStream in(&file);
    in.setCodec("UTF-8");

    // 跳过表头
    if (!in.atEnd()) {
        in.readLine();
    }

    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.isEmpty()) continue;

        QStringList parts = line.split(',');
        // 严格检查：CSV格式应该是15个字段，
        // 但兼容旧格式的8个字段
        if (parts.size() < 8) {
            qWarning() << "[SensorDataManager] 跳过字段数不足的行:" << line;
            continue;
        }
        if (parts.size() > 15) {
            qWarning() << "[SensorDataManager] 跳过字段数过多的行:" << line;
            continue;
        }

        QDateTime dt = QDateTime::fromString(parts[0], "yyyy-MM-dd HH:mm:ss");
        if (!dt.isValid()) {
            qWarning() << "[SensorDataManager] 无效时间戳:" << parts[0];
            continue;
        }

        // 关键：只加载beforeTime之前的数据
        if (dt >= beforeTime) {
            continue;  // 跳过点击时间之后的数据
        }

        SensorData sd;
        // 安全转换，检查每个字段
        bool ok = false;
        sd.temperature = parts[1].toFloat(&ok);
        if (!ok || std::isnan(sd.temperature) || std::isinf(sd.temperature)) {
            qWarning() << "[SensorDataManager] 无效温度值:" << parts[1];
            continue;
        }
        sd.humidity = parts[2].toFloat(&ok);
        if (!ok || std::isnan(sd.humidity) || std::isinf(sd.humidity)) continue;
        sd.pressure = parts[3].toFloat(&ok);
        if (!ok || std::isnan(sd.pressure) || std::isinf(sd.pressure)) continue;
        sd.co2 = parts[4].toFloat(&ok);
        if (!ok || std::isnan(sd.co2) || std::isinf(sd.co2)) continue;


        sd.gas = parts[5].toFloat(&ok);
        if (!ok || std::isnan(sd.gas) || std::isinf(sd.gas)) continue;
        sd.light = parts[6].toFloat(&ok);
        if (!ok || std::isnan(sd.light) || std::isinf(sd.light)) continue;
        // 新格式可选字段
        if (parts.size() >= 11) {
            sd.buzzer = parts[7].toInt() != 0;
            sd.led[0]  = parts.size() > 8  && parts[8].toInt() != 0;
            sd.led[1]  = parts.size() > 9  && parts[9].toInt() != 0;
            sd.relay[0] = parts.size() > 10 && parts[10].toInt() != 0;
            sd.relay[1] = parts.size() > 11 && parts[11].toInt() != 0;
            sd.relay[2] = parts.size() > 12 && parts[12].toInt() != 0;
            sd.relay[3] = parts.size() > 13 && parts[13].toInt() != 0;
        }
        sd.valid = true;

        result.append(qMakePair(dt, sd));
    }

    file.close();
}

// ─────────────────────────────────────────────────────────────────
//  容量管理（3GB 上限，超限清理 1GB）
// ─────────────────────────────────────────────────────────────────
qint64 SensorDataManager::calculateDirSize() const
{
    qint64 totalSize = 0;
    QDir dir(m_dataPath);
    QFileInfoList files = dir.entryInfoList(
        QStringList() << "*.csv",
        QDir::Files
    );
    for (const QFileInfo &fi : files) {
        totalSize += fi.size();
    }
    return totalSize;
}

qint64 SensorDataManager::dataDirSize() const
{
    return calculateDirSize();
}

QString SensorDataManager::dataDirSizeFormatted() const
{
    return formatSize(calculateDirSize());
}

bool SensorDataManager::checkSizeAndClean()
{
    qint64 currentSize = calculateDirSize();
    if (currentSize > MAX_DIR_SIZE) {
        qDebug() << "[SensorDataManager] 数据目录大小"
                 << formatSize(currentSize) << "超过上限"
                 << formatSize(MAX_DIR_SIZE) << "，开始清理...";

        qint64 freed = cleanOldestFiles(CLEAN_TARGET);

        if (freed > 0) {
            emit dataCleaned(freed);
            qDebug() << "[SensorDataManager] 已清理"
                     << formatSize(freed) << "数据"
                     << "当前大小:" << formatSize(calculateDirSize());
            return true;
        }
    }
    return false;
}

qint64 SensorDataManager::cleanOldestFiles(qint64 targetFreeBytes)
{
    QDir dir(m_dataPath);
    QFileInfoList files = dir.entryInfoList(
        QStringList() << "*.csv",
        QDir::Files,
        QDir::Name  // 按文件名排序（文件名=日期，自然按时间升序）
    );

    qint64 freedBytes = 0;

    for (const QFileInfo &fi : files) {
        if (freedBytes >= targetFreeBytes) break;

        QString filePath = fi.absoluteFilePath();
        qint64 fileSize = fi.size();

        if (QFile::remove(filePath)) {
            freedBytes += fileSize;
            qDebug() << "[SensorDataManager] 已删除:" << fi.fileName()
                     << "(" << formatSize(fileSize) << ")";
        }
    }

    return freedBytes;
}

void SensorDataManager::checkAndClean()
{
    checkSizeAndClean();
}

QString SensorDataManager::dataDir() const
{
    return m_dataPath;
}

// ─────────────────────────────────────────────────────────────────
//  工具函数
// ─────────────────────────────────────────────────────────────────
QString SensorDataManager::formatSize(qint64 bytes)
{
    if (bytes < 1024) return QString("%1 B").arg(bytes);
    if (bytes < 1024 * 1024) return QString("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
    if (bytes < 1024 * 1024 * 1024)
        return QString("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1);
    return QString("%1 GB").arg(bytes / (1024.0 * 1024.0 * 1024.0), 0, 'f', 2);
}

QList<QPair<QDateTime, SensorData>> SensorDataManager::getHistoryDataByDate(const QDate &date) const
{
    // 参数检查：如果日期无效，返回空列表
    if (!date.isValid()) {
        qWarning() << "[SensorDataManager] getHistoryDataByDate: 日期无效，返回空列表";
        return QList<QPair<QDateTime, SensorData>>();
    }

    QList<QPair<QDateTime, SensorData>> result;

    QString dateStr = date.toString("yyyy-MM-dd");
    loadDayData(dateStr, result);

    // 同时返回内存缓存中尚未刷盘的数据（最近30秒内的数据）
    for (const auto &pair : m_cache) {
        if (pair.first.date() == date) {
            result.append(pair);
        }
    }

    // 按时间升序排列
    std::sort(result.begin(), result.end(),
              [](const QPair<QDateTime, SensorData> &a,
                 const QPair<QDateTime, SensorData> &b) {
                  return a.first < b.first;
              });

    qDebug() << "[SensorDataManager] getHistoryDataByDate(" << date.toString("yyyy-MM-dd") << ") 返回" << result.size() << "条数据";

    return result;
}

QList<QPair<QDateTime, SensorData>> SensorDataManager::getHistoryDataByDateBefore(const QDate &date, const QDateTime &beforeTime) const
{
    // 参数检查：如果日期或beforeTime无效，返回空列表
    if (!date.isValid() || !beforeTime.isValid()) {
        qWarning() << "[SensorDataManager] getHistoryDataByDateBefore: 参数无效，返回空列表";
        return QList<QPair<QDateTime, SensorData>>();
    }

    QList<QPair<QDateTime, SensorData>> result;

    QString dateStr = date.toString("yyyy-MM-dd");
    loadDayDataBefore(dateStr, result, beforeTime);

    // 同时返回内存缓存中尚未刷盘、且在 beforeTime 之前的数据
    for (const auto &pair : m_cache) {
        if (pair.first.date() == date && pair.first < beforeTime) {
            result.append(pair);
        }
    }

    // 按时间升序排列
    std::sort(result.begin(), result.end(),
              [](const QPair<QDateTime, SensorData> &a,
                 const QPair<QDateTime, SensorData> &b) {
                  return a.first < b.first;
              });

    qDebug() << "[SensorDataManager] getHistoryDataByDateBefore(" << date.toString("yyyy-MM-dd") << "," << beforeTime.toString("HH:mm:ss") << ") 返回" << result.size() << "条数据";

    return result;
}

