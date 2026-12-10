#include "fmt/HopPorts.hpp"

#include <QtTest>

using namespace ProxorGui_fmt;

class HopPortsTest : public QObject {
    Q_OBJECT
private slots:
    void serverPorts() {
        QCOMPARE(Hysteria2ServerPorts("20000-30000"), (QStringList{"20000:30000"}));
        QCOMPARE(Hysteria2ServerPorts("443,20000-30000"), (QStringList{"443:443", "20000:30000"}));
        QCOMPARE(Hysteria2ServerPorts("20000:30000"), (QStringList{"20000:30000"}));
        QCOMPARE(Hysteria2ServerPorts(" 1000-2000 / 3000-4000 "), (QStringList{"1000:2000", "3000:4000"}));
        QVERIFY(Hysteria2ServerPorts("  ").isEmpty());
    }

    void hopInterval() {
        QCOMPARE(Hysteria2HopInterval(10), QStringLiteral("10s"));
        QCOMPARE(Hysteria2HopInterval(0), QString());
    }
};

QTEST_APPLESS_MAIN(HopPortsTest)
#include "hop_ports_test.moc"
