#include <QtTest>

#include "platform/WindowsProxyBypass.hpp"

using namespace ProxorPlatform;

class WindowsProxyBypassTest : public QObject {
    Q_OBJECT
private slots:
    void wildcards() {
        QCOMPARE(WinInetWildcardForCidr("192.168.1.0/24"), QStringLiteral("192.168.1.*"));
        QCOMPARE(WinInetWildcardForCidr("10.0.0.0/8"), QStringLiteral("10.*"));
        QCOMPARE(WinInetWildcardForCidr("10.1.4.0/22"), QStringLiteral("10.1.*"));
        QCOMPARE(WinInetWildcardForCidr("172.20.5.9/32"), QStringLiteral("172.20.5.9"));
        QVERIFY(WinInetWildcardForCidr("10.0.0.0/4").isEmpty());
        QVERIFY(WinInetWildcardForCidr("garbage").isEmpty());
    }
    void list() {
        const auto list = WindowsProxyBypassList({"192.168.1.0/24", "10.8.0.0/16", "192.168.1.0/24"}).split(';');
        for (const auto *entry: {"localhost", "127.*", "169.254.*", "100.64.*", "100.127.*", "192.168.1.*", "10.8.*", "<local>"}) {
            QVERIFY2(list.contains(QString::fromLatin1(entry)), entry);
        }
        // Remote private networks still go to the proxy.
        QVERIFY(!list.contains(QStringLiteral("10.*")));
        QVERIFY(!list.contains(QStringLiteral("192.168.*")));
        QVERIFY(!list.contains(QStringLiteral("100.63.*")));
        QVERIFY(!list.contains(QStringLiteral("100.128.*")));
        QCOMPARE(list.count(QStringLiteral("192.168.1.*")), 1);
        QCOMPARE(list.last(), QStringLiteral("<local>"));
    }
};

QTEST_GUILESS_MAIN(WindowsProxyBypassTest)
#include "windows_proxy_bypass_test.moc"
