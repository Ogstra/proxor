#include "main/Translations.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QLibraryInfo>
#include <QLocale>
#include <QTranslator>

namespace ProxorI18n {
    namespace {
        QString g_current = QStringLiteral("en");

        bool IsShipped(const QString &code) {
            for (const auto &language: AvailableLanguages()) {
                if (language.first == code) return true;
            }
            return false;
        }

        // "ru-RU", "ru_RU" and "ru" all name Russian.
        QString PrimaryCode(const QString &uiLanguage) {
            auto code = uiLanguage.trimmed().toLower();
            code.replace(QLatin1Char('_'), QLatin1Char('-'));
            return code.section(QLatin1Char('-'), 0, 0);
        }

        bool LoadFirst(QTranslator *translator, const QString &fileName, const QStringList &dirs) {
            for (const auto &dir: dirs) {
                if (!dir.isEmpty() && translator->load(fileName, dir)) return true;
            }
            return false;
        }
    } // namespace

    QList<QPair<QString, QString>> AvailableLanguages() {
        // Native names on purpose: someone who cannot read the current language must still find theirs.
        return {
            {QStringLiteral("en"), QStringLiteral("English")},
            {QStringLiteral("ru"), QStringLiteral("Русский")},
        };
    }

    QString ResolveLanguage(const QString &setting, const QStringList &systemUiLanguages) {
        const auto chosen = PrimaryCode(setting);
        if (!chosen.isEmpty() && IsShipped(chosen)) return chosen;
        for (const auto &uiLanguage: systemUiLanguages) {
            const auto code = PrimaryCode(uiLanguage);
            if (IsShipped(code)) return code;
        }
        return QStringLiteral("en");
    }

    void Install(const QString &setting) {
        const auto language = ResolveLanguage(setting, QLocale::system().uiLanguages());
        g_current = QStringLiteral("en");
        if (language == QLatin1String("en")) return;

        auto *app = QCoreApplication::instance();
        auto *own = new QTranslator(app);
        if (!own->load(QStringLiteral(":/i18n/proxor_%1.qm").arg(language))) {
            delete own;
            return;
        }

        // Qt's own strings (standard buttons, file dialogs, context menus). Packaged builds embed
        // the catalog; otherwise use the Qt installation's or a translations folder beside the app.
        auto *qt = new QTranslator(app);
        const auto qtFile = QStringLiteral("qtbase_%1.qm").arg(language);
        if (LoadFirst(qt, qtFile,
                      {QStringLiteral(":/i18n"),
                       QLibraryInfo::path(QLibraryInfo::TranslationsPath),
                       QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("translations")),
                       QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("../Resources/translations"))})) {
            QCoreApplication::installTranslator(qt);
        } else {
            delete qt;
        }
        // Installed last so it wins over Qt's catalog for any shared source text.
        QCoreApplication::installTranslator(own);
        g_current = language;
    }

    QString CurrentLanguage() {
        return g_current;
    }
} // namespace ProxorI18n
