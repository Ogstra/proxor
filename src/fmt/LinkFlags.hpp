#pragma once

// Share-link boolean query flags (Qt Core only, header-only so the tests need no bean machinery).

#include <QString>
#include <QStringList>

namespace ProxorGui_fmt {

// allowInsecure / insecure / allow_insecure: only an explicit 1 or true turns the flag on.
// "0", "false" or an empty value keep certificate verification, whatever the key's presence.
inline bool IsQueryFlagOn(const QString &value) {
    const auto v = value.trimmed();
    return v == QLatin1String("1") || v.compare(QLatin1String("true"), Qt::CaseInsensitive) == 0;
}

// Transport names other clients use for what sing-box calls "tcp" and "http".
inline QString NormalizeNetwork(const QString &network) {
    if (network == QLatin1String("raw")) return QStringLiteral("tcp"); // Xray's newer name
    if (network == QLatin1String("h2")) return QStringLiteral("http");
    return network;
}

// "h2, http/1.1" -> {"h2", "http/1.1"}: a kept space made the server see an unknown ALPN or host.
inline QStringList SplitCommaList(const QString &value) {
    QStringList list;
    for (const auto &item: value.split(QLatin1Char(','))) {
        const auto trimmed = item.trimmed();
        if (!trimmed.isEmpty()) list << trimmed;
    }
    return list;
}

} // namespace ProxorGui_fmt
