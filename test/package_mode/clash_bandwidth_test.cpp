#include <QtTest>

#include "sub/ClashBandwidth.hpp"

using ProxorGui_sub::ClashBandwidthMbps;

class ClashBandwidthTest : public QObject {
    Q_OBJECT
private slots:
    void parses_data() {
        QTest::addColumn<QString>("value");
        QTest::addColumn<int>("mbps");
        QTest::newRow("bare number") << "30" << 30;
        QTest::newRow("Mbps with space") << "30 Mbps" << 30;
        QTest::newRow("Mbps without space") << "200Mbps" << 200;
        QTest::newRow("Gbps") << "1 Gbps" << 1000;
        QTest::newRow("fraction Gbps") << "1.5 Gbps" << 1500;
        QTest::newRow("Kbps") << "500 Kbps" << 1;
        QTest::newRow("lower case") << "100 mbps" << 100;
        QTest::newRow("megabytes") << "10 MB" << 80;
        QTest::newRow("megabits short") << "10 Mb" << 10;
        QTest::newRow("per second") << "10 MB/s" << 80;
        QTest::newRow("empty") << "" << 0;
        QTest::newRow("garbage") << "fast" << 0;
        QTest::newRow("unknown unit") << "10 Xbps" << 0;
        QTest::newRow("zero") << "0" << 0;
    }
    void parses() {
        QFETCH(QString, value);
        QFETCH(int, mbps);
        QCOMPARE(ClashBandwidthMbps(value), mbps);
    }
};

QTEST_GUILESS_MAIN(ClashBandwidthTest)
#include "clash_bandwidth_test.moc"
