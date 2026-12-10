#pragma once

// Hysteria2 port hopping for sing-box (header-only, Qt Core only so it is unit tested).

#include <QRegularExpression>
#include <QStringList>

namespace ProxorGui_fmt {

// sing-box wants server_ports as a list of "start:end" entries (a single port is "p:p"). Share links
// write ranges as 20000-30000 and separate them with commas; Clash also uses "/".
inline QStringList Hysteria2ServerPorts(const QString &hopPort) {
    QStringList out;
    const auto parts = hopPort.split(QRegularExpression(QStringLiteral("[,/;\\s]+")), Qt::SkipEmptyParts);
    for (auto part : parts) {
        part = part.trimmed();
        part.replace(QLatin1Char('-'), QLatin1Char(':'));
        if (!part.contains(QLatin1Char(':'))) part = part + QLatin1Char(':') + part;
        out << part;
    }
    return out;
}

// hop_interval is a duration string in sing-box; Proxor stores whole seconds.
inline QString Hysteria2HopInterval(int seconds) {
    return seconds > 0 ? QString::number(seconds) + QLatin1Char('s') : QString();
}

} // namespace ProxorGui_fmt
