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
    void stripsCustomConfig() {
        QJsonObject p{{"addr", "a.example"}, {"c_cfg", "{}"}, {"c_out", "{}"}};
        QVERIFY(StripCustomCoreConfig("vless", p));
        QCOMPARE(p, (QJsonObject{{"addr", "a.example"}}));
        QVERIFY(!ProfileJsonHasCustomCoreConfig("vless", p));
    }
    void fullConfigIsDropped() {
        QJsonObject p{{"core", "internal-full"}, {"cs", "{}"}};
        QVERIFY(!StripCustomCoreConfig("custom", p));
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
