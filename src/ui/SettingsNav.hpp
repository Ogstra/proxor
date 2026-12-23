#pragma once

#include "ui/ThemeManager.hpp"

#include <QListWidget>

// The section list at the left of Settings and of its Routing page.
inline void StyleSettingsNav(QListWidget *nav, const QString &themeName) {
    int verticalPadding = 4;
    QString style = QStringLiteral("QListWidget::item{padding:4px 10px;}");
    const bool isSystem = themeManager->NormalizeTheme(themeName) == QStringLiteral("System");
#ifdef Q_OS_MACOS
    // Dormant today: NormalizeTheme maps System to Fusion on macOS, so this branch only runs once the
    // native System theme is enabled again.
    if (isSystem) {
        // Sidebar-like navigation that follows light/dark through palette roles.
        verticalPadding = 6;
        style = QStringLiteral(
            "QListWidget{background:transparent;border:none;outline:0;}"
            "QListWidget::item{padding:5px 12px;margin:1px 6px;border-radius:6px;}"
            "QListWidget::item:selected{background:palette(highlight);color:palette(highlighted-text);}"
        );
    }
#endif
    if (!isSystem) {
        style += QStringLiteral(
            "QListWidget::item:selected{background:palette(highlight);color:palette(highlighted-text);}"
            "QListWidget::item:selected:active{background:palette(highlight);color:palette(highlighted-text);}"
            "QListWidget::item:selected:!active{background:palette(highlight);color:palette(highlighted-text);}"
        );
    }
    nav->setStyleSheet(style);
    nav->ensurePolished();
    // Under the dark theme's application style sheet the rows are laid out without the item padding but painted
    // with it, so the selected row covered its neighbours. An explicit size keeps both equal.
    const auto metrics = nav->fontMetrics();
    for (int i = 0; i < nav->count(); ++i) {
        auto *item = nav->item(i);
        item->setSizeHint(QSize(metrics.horizontalAdvance(item->text()) + 24, metrics.height() + 2 * verticalPadding));
    }
}
