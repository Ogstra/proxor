#pragma once

#include <QList>
#include <QPair>
#include <QString>
#include <QStringList>

namespace ProxorI18n {
    // UI languages the app ships, as {code, native name}. English is the source language and
    // needs no translation file. The code is what Settings stores; an empty code means "follow
    // the system language".
    QList<QPair<QString, QString>> AvailableLanguages();

    // The language to use for a stored setting and the system's preferred UI languages (most
    // preferred first, BCP 47 like "ru-RU"). Unknown or empty settings follow the system list,
    // and anything not shipped falls back to English.
    QString ResolveLanguage(const QString &setting, const QStringList &systemUiLanguages);

    // Installs the app and Qt translators for the setting. Call once after QApplication exists
    // and before any window is created; a change takes effect after a restart.
    void Install(const QString &setting);

    // The language that Install() chose ("en" when nothing was installed).
    QString CurrentLanguage();
} // namespace ProxorI18n
