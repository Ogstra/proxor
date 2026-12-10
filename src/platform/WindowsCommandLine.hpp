#pragma once

#include <QString>
#include <QStringList>

namespace ProxorPlatform {
    // One argument quoted for CommandLineToArgvW / the MSVC runtime: wrapped in quotes, a quote inside is
    // escaped, and backslashes are doubled where they come before a quote (including the closing one), so
    // "D:\Proxor\" no longer swallows the closing quote and the next argument with it.
    inline QString WindowsQuoteArgument(const QString &arg) {
        QString out = QStringLiteral("\"");
        int backslashes = 0;
        for (const QChar c: arg) {
            if (c == QLatin1Char('\\')) {
                ++backslashes;
                continue;
            }
            if (c == QLatin1Char('"')) {
                out += QString(backslashes * 2 + 1, QLatin1Char('\\'));
                out += c;
            } else {
                out += QString(backslashes, QLatin1Char('\\'));
                out += c;
            }
            backslashes = 0;
        }
        out += QString(backslashes * 2, QLatin1Char('\\'));
        out += QLatin1Char('"');
        return out;
    }

    inline QString WindowsJoinArguments(const QStringList &args) {
        QStringList quoted;
        for (const auto &a: args) quoted += WindowsQuoteArgument(a);
        return quoted.join(QLatin1Char(' '));
    }
} // namespace ProxorPlatform
