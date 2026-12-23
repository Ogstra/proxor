#include <QtTest>

#include "db/DnsStrategy.hpp"

using ProxorGui::ApplyDnsStrategies;

class DnsStrategyTest : public QObject {
    Q_OBJECT

    const QJsonObject fake{{"inbound", "tun-in"}, {"query_type", QJsonArray{1, 28}}, {"server", "dns-fake"}};
    const QJsonObject remote{{"domain_suffix", QJsonArray{"r.example"}}, {"server", "dns-remote"}};
    const QJsonObject direct{{"domain_suffix", QJsonArray{"d.example"}}, {"server", "dns-direct"}};

    QJsonObject applied(const QString &remoteStrategy, const QString &directStrategy) const {
        QJsonObject dns{{"servers", QJsonArray{QJsonObject{{"tag", "dns-remote"}}, QJsonObject{{"tag", "dns-direct"}}}},
                        {"rules", QJsonArray{remote, direct, fake}}};
        ApplyDnsStrategies(dns, {{"dns-remote", remoteStrategy}, {"dns-direct", directStrategy}});
        for (const auto &rule: dns["rules"].toArray()) {
            // 1.14 rejects the config when a rule has one.
            if (rule.toObject().contains("strategy")) qFatal("strategy left on a DNS rule");
        }
        return dns;
    }
    static QJsonObject empty(QJsonObject rule, int type) {
        rule.remove("server");
        rule["query_type"] = QJsonArray{type};
        rule["action"] = "predefined";
        rule["rcode"] = "NOERROR";
        return rule;
    }

private slots:
    void nothingSet() {
        const auto dns = applied("", "");
        QVERIFY(!dns.contains("strategy"));
        QCOMPARE(dns["rules"].toArray(), (QJsonArray{remote, direct, fake}));
    }
    void finalServerSetsTheDefault() {
        const auto dns = applied("ipv4_only", "");
        QCOMPARE(dns["strategy"].toString(), QString("ipv4_only"));
        QCOMPARE(dns["rules"].toArray(), (QJsonArray{remote, direct, fake}));
    }
    void sameOnBoth() {
        const auto dns = applied("ipv4_only", "ipv4_only");
        QCOMPARE(dns["strategy"].toString(), QString("ipv4_only"));
        QCOMPARE(dns["rules"].toArray(), (QJsonArray{remote, direct, fake}));
    }
    void otherServerOnly() {
        const auto dns = applied("prefer_ipv4", "ipv4_only");
        QCOMPARE(dns["strategy"].toString(), QString("prefer_ipv4"));
        QCOMPARE(dns["rules"].toArray(), (QJsonArray{remote, empty(direct, 28), direct, fake}));
    }
    void opposite() {
        const auto dns = applied("ipv4_only", "ipv6_only");
        QVERIFY(!dns.contains("strategy"));
        QCOMPARE(dns["rules"].toArray(),
                 (QJsonArray{empty(remote, 28), remote, empty(direct, 1), direct, fake, empty({}, 28)}));
    }
};

QTEST_GUILESS_MAIN(DnsStrategyTest)
#include "dns_strategy_test.moc"
