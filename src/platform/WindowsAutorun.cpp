#include "WindowsAutorun.hpp"

namespace ProxorPlatform {

namespace {
QString Quote(const QString &value) { return QStringLiteral("\"") + value + QStringLiteral("\""); }
} // namespace

QString WindowsAutorunCommand(const QString &nativeExePath, bool useAppdata, const QString &appdataDir) {
    QString cmd = Quote(nativeExePath) + QStringLiteral(" -tray");
    if (useAppdata) {
        cmd += QStringLiteral(" -appdata");
        if (!appdataDir.isEmpty()) {
            // CommandLineToArgvW reads \" as an escaped quote: trailing backslashes are doubled so the
            // closing quote still ends the argument (D:\ stays D:\).
            QString dir = appdataDir;
            int trailing = 0;
            while (trailing < dir.size() && dir.at(dir.size() - 1 - trailing) == QLatin1Char('\\')) ++trailing;
            dir += QString(trailing, QLatin1Char('\\'));
            cmd += QStringLiteral(" ") + Quote(dir);
        }
    }
    return cmd;
}

QString WindowsAutorunTarget(const QString &value) {
    const QString v = value.trimmed();
    if (v.startsWith(QLatin1Char('"'))) {
        const int end = v.indexOf(QLatin1Char('"'), 1);
        return end > 0 ? v.mid(1, end - 1) : v.mid(1);
    }
    const int space = v.indexOf(QLatin1Char(' '));
    return space >= 0 ? v.left(space) : v;
}

bool ShouldRefreshWindowsAutorun(const QString &existing, const QString &expected, const QString &thisExe,
                                 bool existingTargetExists) {
    if (existing.trimmed().isEmpty() || existing == expected) return false;
    if (!existingTargetExists) return true;
    return WindowsAutorunTarget(existing).compare(thisExe, Qt::CaseInsensitive) == 0;
}

} // namespace ProxorPlatform
