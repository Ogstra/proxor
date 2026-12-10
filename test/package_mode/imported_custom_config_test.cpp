#include <QtTest>

#include "sub/ImportedCustomConfig.hpp"

using namespace ProxorGui_sub;

class ImportedCustomConfigTest : public QObject {
    Q_OBJECT
private slots:
    void detectsCustomConfig() {
        QVERIFY(!ProfileJsonHasCustomCoreConfig("vless", QJsonObject{{"addr", "a.example"}, {"c_cfg", ""}, {"c_out", "  "}}));
        QVERIFY(ProfileJsonHasCustomCoreConfig("vless", QJsonObject{{"c_cfg", "{\"inbounds\":[]}"}}));
        QVERIFY(ProfileJsonHasCustomCoreConfig("trojan", QJsonObject{{"c_out", "{\"detour\":\"x\"}"}}));
        QVERIFY(ProfileJsonHasCustomCoreConfig("custom", QJsonObject{{"core", "internal-full"}, {"cs", "{}"}}));
        QVERIFY(!ProfileJsonHasCustomCoreConfig("custom", QJsonObject{{"core", "internal"}, {"cs", "{}"}}));
    }
    void questionSaysSourceAndCount() {
        QVERIFY(ImportedCustomConfigQuestion("My VPN", 3, 20).startsWith("Subscription \"My VPN\" has 3 profiles of its 20 with"));
        QVERIFY(ImportedCustomConfigQuestion("", 1, 1).startsWith("This import has its only profile with"));
        QVERIFY(ImportedCustomConfigQuestion(" ", 4, 4).startsWith("This import has all 4 of its profiles with"));
        QVERIFY(ImportedCustomConfigQuestion("S", 1, 5).startsWith("Subscription \"S\" has 1 profile of its 5 with"));
    }
    void logUsesPluralsAndSkipsZero() {
        QCOMPARE(ImportedCustomConfigLog(0, 0), QString());
        QCOMPARE(ImportedCustomConfigLog(1, 0), QString("Import: Removed the custom core config of 1 profile (Settings > Subscriptions)."));
        QCOMPARE(ImportedCustomConfigLog(0, 1), QString("Import: Left out 1 profile that replaces the whole core config (Settings > Subscriptions)."));
        QCOMPARE(ImportedCustomConfigLog(2, 3),
                 QString("Import: Removed the custom core config of 2 profiles and left out 3 profiles that replace the whole core config (Settings > Subscriptions)."));
    }
    void policyDefaultsToRemove() {
        QCOMPARE(ImportedCustomConfigPolicyFromInt(0), ImportedCustomConfigPolicy::Remove);
        QCOMPARE(ImportedCustomConfigPolicyFromInt(1), ImportedCustomConfigPolicy::Ask);
        QCOMPARE(ImportedCustomConfigPolicyFromInt(2), ImportedCustomConfigPolicy::Keep);
        QCOMPARE(ImportedCustomConfigPolicyFromInt(7), ImportedCustomConfigPolicy::Remove);
        QCOMPARE(ImportedCustomConfigPolicyFromInt(-1), ImportedCustomConfigPolicy::Remove);
    }
};

QTEST_GUILESS_MAIN(ImportedCustomConfigTest)
#include "imported_custom_config_test.moc"
