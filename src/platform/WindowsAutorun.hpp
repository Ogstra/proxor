#pragma once

// Windows "Start with system" Run-key value (Qt Core only, so it is tested on every runner).

#include <QString>

namespace ProxorPlatform {

// "<exe>" -tray, plus -appdata ["<dir>"] when Proxor runs from an appdata directory, like the Linux and
// macOS autostart entries. nativeExePath uses backslashes.
QString WindowsAutorunCommand(const QString &nativeExePath, bool useAppdata, const QString &appdataDir);

// The executable a Run value starts: the first quoted token, or the text up to the first space.
QString WindowsAutorunTarget(const QString &value);

// Rewrite an existing entry that is not the expected one when it starts this same executable (older
// arguments) or an executable that no longer exists (the portable folder was moved). An entry of
// another Proxor that still exists is left alone.
bool ShouldRefreshWindowsAutorun(const QString &existing, const QString &expected, const QString &thisExe,
                                 bool existingTargetExists);

} // namespace ProxorPlatform
