#pragma once

// Share-link boolean query flags (Qt Core only, header-only so the tests need no bean machinery).

#include <QString>

namespace ProxorGui_fmt {

// allowInsecure / insecure / allow_insecure: only an explicit 1 or true turns the flag on.
// "0", "false" or an empty value keep certificate verification, whatever the key's presence.
inline bool IsQueryFlagOn(const QString &value) {
    const auto v = value.trimmed();
    return v == QLatin1String("1") || v.compare(QLatin1String("true"), Qt::CaseInsensitive) == 0;
}

} // namespace ProxorGui_fmt
