#include "systemstats.h"

#include <QDir>
#include <QFile>
#include <QStorageInfo>

namespace {
QByteArray readValue(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readLine().trimmed() : QByteArray();
}

QJsonValue memoryUsage()
{
    QFile file("/proc/meminfo");
    if (!file.open(QIODevice::ReadOnly)) return {};

    qint64 total = -1;
    qint64 available = -1;
    while (total < 0 || available < 0) {
        const auto line = file.readLine();
        if (line.isEmpty()) break;
        const auto fields = line.simplified().split(' ');
        if (fields.size() < 2) continue;
        bool ok = false;
        if (fields[0] == "MemTotal:") {
            const qint64 value = fields[1].toLongLong(&ok);
            if (ok) total = value;
        } else if (fields[0] == "MemAvailable:") {
            const qint64 value = fields[1].toLongLong(&ok);
            if (ok) available = value;
        }
    }

    if (total <= 0 || available < 0 || available > total) return {};
    return QJsonObject{{"used", (total - available) * 1024}, {"total", total * 1024}};
}

QJsonValue diskUsage()
{
    const QStorageInfo root("/");
    const qint64 total = root.bytesTotal();
    const qint64 free = root.bytesFree();
    if (!root.isValid() || !root.isReady() || total <= 0 || free < 0 || free > total) return {};
    return QJsonObject{{"used", total - free}, {"total", total}};
}

std::optional<int> temperatureAt(const QString &path)
{
    bool ok = false;
    const int value = readValue(path).toInt(&ok);
    // Reject sensor error sentinels outside the operating range.
    if (!ok || value < -40000 || value > 150000) return std::nullopt;
    return value;
}

QJsonValue cpuTemperature()
{
    const QDir hwmon("/sys/class/hwmon");
    std::optional<int> hottest;
    for (const QString &entry : hwmon.entryList({"hwmon*"}, QDir::Dirs)) {
        const QDir sensor(hwmon.filePath(entry));
        const auto driver = readValue(sensor.filePath("name"));
        std::optional<int> temperature;
        if (driver == "coretemp") {
            temperature = temperatureAt(sensor.filePath("temp1_input"));
            if (!temperature) {
                for (const QString &input : sensor.entryList({"temp*_input"}, QDir::Files)) {
                    temperature = qMax(temperature, temperatureAt(sensor.filePath(input)));
                }
            }
        } else if (driver == "k10temp" || driver == "zenpower") {
            // Prefer the die reading when exposed alongside the control reading.
            if (readValue(sensor.filePath("temp2_label")) == "Tdie") {
                temperature = temperatureAt(sensor.filePath("temp2_input"));
            }
            if (!temperature) temperature = temperatureAt(sensor.filePath("temp1_input"));
        }
        hottest = qMax(hottest, temperature);
    }

    if (!hottest) {
        const QDir thermal("/sys/class/thermal");
        for (const QString &entry : thermal.entryList({"thermal_zone*"}, QDir::Dirs)) {
            const QDir zone(thermal.filePath(entry));
            const auto type = readValue(zone.filePath("type"));
            if (type == "x86_pkg_temp" || type == "cpu-thermal" || type == "cpu_thermal") {
                hottest = qMax(hottest, temperatureAt(zone.filePath("temp")));
            }
        }
    }

    return hottest ? QJsonValue(*hottest / 1000.0) : QJsonValue();
}
}

QJsonValue SystemStats::cpuUsage()
{
    const auto fields = readValue("/proc/stat").simplified().split(' ');
    if (fields.size() < 9 || fields[0] != "cpu") {
        reset();
        return {};
    }

    CpuTicks current{};
    // Guest time is already accounted for in user and nice.
    for (int index = 1; index <= 8; ++index) {
        bool ok = false;
        const auto ticks = fields[index].toULongLong(&ok);
        if (!ok) {
            reset();
            return {};
        }
        if (index == 4 || index == 5) current.idle += ticks;
        else current.busy += ticks;
    }

    const auto previous = m_previousCpu;
    m_previousCpu = current;
    if (!previous || current.idle < previous->idle || current.busy < previous->busy) return {};
    const auto busy = current.busy - previous->busy;
    const auto total = busy + current.idle - previous->idle;
    return total ? QJsonValue(100.0 * busy / total) : QJsonValue();
}

QJsonObject SystemStats::sample()
{
    return {{"cpu", cpuUsage()}, {"memory", memoryUsage()}, {"disk", diskUsage()}, {"temperature", cpuTemperature()}};
}
