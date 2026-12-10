#include <QtTest>

#include "platform/HostsBlock.hpp"

using ProxorPlatform::RemoveProxorHostsBlock;

class HostsBlockTest : public QObject {
    Q_OBJECT
private slots:
    void removesBlock() {
        const QString in = "127.0.0.1 localhost\r\n\r\n# BEGIN PROXOR HOSTS\r\n10.0.0.1 nas\r\n# END PROXOR HOSTS\r\n192.168.1.5 printer\r\n";
        QCOMPARE(RemoveProxorHostsBlock(in), QStringLiteral("127.0.0.1 localhost\r\n\r\n192.168.1.5 printer"));
    }
    void keepsUserLinesWithoutEnd() {
        const QString in = "127.0.0.1 localhost\n# BEGIN PROXOR HOSTS\n10.0.0.1 nas\n192.168.1.5 printer\n";
        QCOMPARE(RemoveProxorHostsBlock(in), QStringLiteral("127.0.0.1 localhost\r\n10.0.0.1 nas\r\n192.168.1.5 printer"));
    }
    void strayEndAndTwoBlocks() {
        const QString in = "# END PROXOR HOSTS\na\n# BEGIN PROXOR HOSTS\nx\n# END PROXOR HOSTS\nb\n# BEGIN PROXOR HOSTS\ny\n# END PROXOR HOSTS\n";
        QCOMPARE(RemoveProxorHostsBlock(in), QStringLiteral("a\r\nb"));
    }
    void nestedBeginKeepsFirstOpen() {
        const QString in = "# BEGIN PROXOR HOSTS\nuser\n# BEGIN PROXOR HOSTS\nx\n# END PROXOR HOSTS\nz";
        QCOMPARE(RemoveProxorHostsBlock(in), QStringLiteral("user\r\nz"));
    }
};

QTEST_GUILESS_MAIN(HostsBlockTest)
#include "hosts_block_test.moc"
