#pragma once

// Pure decisions for hiding to the system tray (Qt Core only). With no tray host the window must stay
// reachable: minimize instead of hide, and show it instead of starting hidden.

#include "platform/PlatformCapabilities.hpp"

#include <QString>

namespace ProxorPlatform {

enum class CloseAction { HideToTray, Minimize };
CloseAction DecideCloseAction(const CapabilityStatus &tray);

enum class StartupVisibility { ShowWindow, StayHidden, WaitForTray };
StartupVisibility DecideStartupVisibility(bool startHidden, const CapabilityStatus &tray, int waitedMs, int maxWaitMs);

// Tray click, "Show window" and its hotkey toggle the window. A minimized window is still
// isVisible() in Qt, so it counts as not shown: the toggle restores it instead of hiding it.
enum class TrayToggle { Show, Hide };
TrayToggle DecideTrayToggle(bool windowVisible, bool windowMinimized);

QString NoTrayCloseNotice(const CapabilityStatus &tray);
QString NoTrayStartupNotice(const CapabilityStatus &tray);

} // namespace ProxorPlatform
