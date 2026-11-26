#pragma once

#include <QJsonObject>
#include <QtGlobal>
#include <optional>

class SystemStats {
public:
    QJsonObject sample();
    void reset() { m_previousCpu.reset(); }

private:
    struct CpuTicks {
        quint64 busy;
        quint64 idle;
    };

    std::optional<CpuTicks> m_previousCpu;
    QJsonValue cpuUsage();
};
