#include "fmt/LinkFlags.hpp"

#include <QtTest>

using ProxorGui_fmt::IsQueryFlagOn;

class LinkFlagsTest : public QObject {
    Q_OBJECT
private slots:
    void explicitOnOnly() {
        QVERIFY(IsQueryFlagOn("1"));
        QVERIFY(IsQueryFlagOn("true"));
        QVERIFY(IsQueryFlagOn("True"));
        QVERIFY(IsQueryFlagOn(" 1 "));
        QVERIFY(!IsQueryFlagOn("0"));
        QVERIFY(!IsQueryFlagOn("false"));
        QVERIFY(!IsQueryFlagOn(""));
        QVERIFY(!IsQueryFlagOn("no"));
    }
};

QTEST_APPLESS_MAIN(LinkFlagsTest)
#include "link_flags_test.moc"
