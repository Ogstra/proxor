#include "platform/WindowsAutorun.hpp"

#include <QtTest>

using namespace ProxorPlatform;

class WindowsAutorunTest : public QObject {
    Q_OBJECT
private slots:
    void command() {
        const QString exe = QStringLiteral(R"(C:\Tools\Proxor\proxor.exe)");
        QCOMPARE(WindowsAutorunCommand(exe, false, {}), QStringLiteral(R"("C:\Tools\Proxor\proxor.exe" -tray)"));
        QCOMPARE(WindowsAutorunCommand(exe, true, {}), QStringLiteral(R"("C:\Tools\Proxor\proxor.exe" -tray -appdata)"));
        QCOMPARE(WindowsAutorunCommand(exe, true, QStringLiteral(R"(D:\My Data\)")),
                 QStringLiteral(R"("C:\Tools\Proxor\proxor.exe" -tray -appdata "D:\My Data\\")"));
        QCOMPARE(WindowsAutorunCommand(exe, true, QStringLiteral(R"(D:\Data)")),
                 QStringLiteral(R"("C:\Tools\Proxor\proxor.exe" -tray -appdata "D:\Data")"));
        QCOMPARE(WindowsAutorunCommand(exe, true, QStringLiteral(R"(D:\)")),
                 QStringLiteral(R"("C:\Tools\Proxor\proxor.exe" -tray -appdata "D:\\")"));
    }

    void target() {
        QCOMPARE(WindowsAutorunTarget(QStringLiteral(R"("C:\A B\proxor.exe" -tray)")), QStringLiteral(R"(C:\A B\proxor.exe)"));
        QCOMPARE(WindowsAutorunTarget(QStringLiteral(R"(C:\A\proxor.exe -tray)")), QStringLiteral(R"(C:\A\proxor.exe)"));
        QCOMPARE(WindowsAutorunTarget(QString()), QString());
    }

    void refresh() {
        const QString thisExe = QStringLiteral(R"(C:\New\proxor.exe)");
        const QString expected = WindowsAutorunCommand(thisExe, false, {});
        QVERIFY(!ShouldRefreshWindowsAutorun({}, expected, thisExe, false));
        QVERIFY(!ShouldRefreshWindowsAutorun(expected, expected, thisExe, true));
        // Moved portable folder: the old target is gone.
        QVERIFY(ShouldRefreshWindowsAutorun(QStringLiteral(R"("C:\Old\proxor.exe" -tray)"), expected, thisExe, false));
        // Same executable, older arguments.
        QVERIFY(ShouldRefreshWindowsAutorun(QStringLiteral(R"("c:\new\PROXOR.exe" -tray -appdata)"), expected, thisExe, true));
        // Another Proxor that still exists keeps its entry.
        QVERIFY(!ShouldRefreshWindowsAutorun(QStringLiteral(R"("C:\Other\proxor.exe" -tray)"), expected, thisExe, true));
    }
};

QTEST_APPLESS_MAIN(WindowsAutorunTest)
#include "windows_autorun_test.moc"
