#pragma once

#include <QString>
#include <QStringList>

namespace ProxorPlatform {
    inline constexpr char kProxorHostsBegin[] = "# BEGIN PROXOR HOSTS";
    inline constexpr char kProxorHostsEnd[] = "# END PROXOR HOSTS";

    // The hosts file without Proxor's block(s), CRLF line endings, trailing blank lines dropped. Only lines
    // between a BEGIN marker and its END marker go: a BEGIN with no END after it (the file was edited by
    // hand) loses just that marker line, so the user's own entries below it are never deleted.
    inline QString RemoveProxorHostsBlock(QString text) {
        text.replace(QStringLiteral("\r\n"), QStringLiteral("\n")).replace(QLatin1Char('\r'), QLatin1Char('\n'));
        const auto lines = text.split(QLatin1Char('\n'));
        QStringList kept;
        for (int i = 0; i < lines.size(); ++i) {
            const auto trimmed = lines[i].trimmed();
            if (trimmed == QLatin1String(kProxorHostsEnd)) continue; // stray END
            if (trimmed != QLatin1String(kProxorHostsBegin)) {
                kept += lines[i];
                continue;
            }
            int end = -1;
            for (int j = i + 1; j < lines.size(); ++j) {
                const auto t = lines[j].trimmed();
                if (t == QLatin1String(kProxorHostsEnd)) {
                    end = j;
                    break;
                }
                if (t == QLatin1String(kProxorHostsBegin)) break; // a new block starts first
            }
            if (end >= 0) i = end; // skip the whole block
        }
        while (!kept.isEmpty() && kept.last().trimmed().isEmpty()) kept.removeLast();
        return kept.join(QStringLiteral("\r\n"));
    }
} // namespace ProxorPlatform
