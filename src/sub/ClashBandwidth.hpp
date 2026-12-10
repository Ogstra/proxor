#pragma once

#include <QRegularExpression>
#include <QString>

#include <algorithm>
#include <cmath>

namespace ProxorGui_sub {
    // Clash/mihomo "up"/"down" for Hysteria: a bare number is Mbps; otherwise a number with a unit, as
    // Hysteria reads it: bps/Kbps/Mbps/Gbps/Tbps, b/Kb/Mb/Gb/Tb (bits) or B/KB/MB/GB/TB (bytes, so 8x),
    // with or without a space. Returns whole Mbps (at least 1 for a positive rate), or 0 when unreadable.
    inline int ClashBandwidthMbps(const QString &value) {
        static const QRegularExpression re(QStringLiteral(R"(^\s*([0-9]+(?:\.[0-9]+)?)\s*([A-Za-z]*)(?:/s)?\s*$)"));
        const auto m = re.match(value);
        if (!m.hasMatch()) return 0;
        const double number = m.captured(1).toDouble();
        QString unit = m.captured(2);
        double bitsPerUnit;
        if (unit.isEmpty()) {
            bitsPerUnit = 1e6;
        } else {
            const QString lower = unit.toLower();
            const bool bps = lower.endsWith(QStringLiteral("bps"));
            const QChar prefix = bps ? (lower.size() > 3 ? lower[0] : QChar()) : (unit.size() > 1 ? lower[0] : QChar());
            const QString base = bps ? QStringLiteral("bps") : unit.right(1);
            if (!bps && base != QStringLiteral("b") && base != QStringLiteral("B")) return 0;
            if ((bps && lower.size() > 4) || (!bps && unit.size() > 2)) return 0;
            double scale = 1;
            if (prefix == 'k') scale = 1e3;
            else if (prefix == 'm') scale = 1e6;
            else if (prefix == 'g') scale = 1e9;
            else if (prefix == 't') scale = 1e12;
            else if (!prefix.isNull()) return 0;
            bitsPerUnit = scale * (base == QStringLiteral("B") ? 8 : 1);
        }
        const double mbps = number * bitsPerUnit / 1e6;
        if (mbps <= 0) return 0;
        if (mbps > 1e6) return 1000000;
        return std::max(1, static_cast<int>(std::lround(mbps)));
    }
} // namespace ProxorGui_sub
