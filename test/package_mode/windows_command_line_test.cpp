#include <QtTest>

#include "platform/WindowsCommandLine.hpp"

using namespace ProxorPlatform;

// Reference splitter with the CommandLineToArgvW rules, so the test runs on every OS.
static QStringList SplitLikeWindows(const QString &cmd) {
    QStringList args;
    QString cur;
    bool inQuotes = false, have = false;
    for (int i = 0; i < cmd.size();) {
        const QChar c = cmd[i];
        if (c == '\\') {
            int n = 0;
            while (i < cmd.size() && cmd[i] == '\\') { ++n; ++i; }
            if (i < cmd.size() && cmd[i] == '"') {
                cur += QString(n / 2, '\\');
                if (n % 2) { cur += '"'; ++i; } // escaped quote
                have = true;
            } else {
                cur += QString(n, '\\');
                have = true;
            }
            continue;
        }
        if (c == '"') { inQuotes = !inQuotes; have = true; ++i; continue; }
        if (c == ' ' && !inQuotes) {
            if (have) { args += cur; cur.clear(); have = false; }
            ++i;
            continue;
        }
        cur += c; have = true; ++i;
    }
    if (have) args += cur;
    return args;
}

class WindowsCommandLineTest : public QObject {
    Q_OBJECT
private slots:
    void roundTrips_data() {
        QTest::addColumn<QStringList>("args");
        QTest::newRow("plain") << QStringList{"run", "-c", "config.json"};
        QTest::newRow("spaces") << QStringList{"-c", "C:\\Users\\John Smith\\AppData\\cfg.json"};
        QTest::newRow("trailing backslash") << QStringList{"-appdata", "D:\\Proxor\\", "-tray"};
        QTest::newRow("quote inside") << QStringList{"say \"hi\"", "x"};
        QTest::newRow("backslash before quote") << QStringList{"a\\\"b", "c"};
        QTest::newRow("empty") << QStringList{"", "x"};
        QTest::newRow("unc") << QStringList{"\\\\server\\share\\", "y"};
    }
    void roundTrips() {
        QFETCH(QStringList, args);
        QCOMPARE(SplitLikeWindows(WindowsJoinArguments(args)), args);
    }
};

QTEST_GUILESS_MAIN(WindowsCommandLineTest)
#include "windows_command_line_test.moc"
