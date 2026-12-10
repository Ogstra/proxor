#include <QtTest>

#include "main/Translations.hpp"

using namespace ProxorI18n;

class TranslationsTest : public QObject {
    Q_OBJECT
private slots:
    void explicitSettingWins() {
        QCOMPARE(ResolveLanguage("ru", {"en-US"}), QString("ru"));
        QCOMPARE(ResolveLanguage("en", {"ru-RU"}), QString("en"));
    }
    void autoFollowsSystemOrder() {
        QCOMPARE(ResolveLanguage("", {"ru-RU", "en-US"}), QString("ru"));
        QCOMPARE(ResolveLanguage("", {"ru_RU"}), QString("ru"));
        QCOMPARE(ResolveLanguage("", {"de-DE", "ru-RU"}), QString("ru"));
        QCOMPARE(ResolveLanguage("", {"en-GB", "ru-RU"}), QString("en"));
    }
    void unknownFallsBackToEnglish() {
        QCOMPARE(ResolveLanguage("", {"de-DE", "fr-FR"}), QString("en"));
        QCOMPARE(ResolveLanguage("", {}), QString("en"));
        // A stored language that is no longer shipped follows the system instead.
        QCOMPARE(ResolveLanguage("xx", {"ru-RU"}), QString("ru"));
    }
    void englishIsAlwaysOffered() {
        const auto languages = AvailableLanguages();
        QVERIFY(!languages.isEmpty());
        QCOMPARE(languages.first().first, QString("en"));
    }
};

QTEST_GUILESS_MAIN(TranslationsTest)
#include "translations_test.moc"
