#include "ui/GroupSort.hpp"

#include <QtTest>
#include <algorithm>

using namespace GroupSortMethod;

class GroupSortTest : public QObject {
    Q_OBJECT
private slots:
    void measuredThenFailedThenUntested() {
        struct P { int id, latency; };
        QList<P> ps = {{1, 0}, {2, 120}, {3, -1}, {4, 20}, {5, 120}, {6, 1000}};
        std::sort(ps.begin(), ps.end(), [](const P &a, const P &b) { return LatencyLess(a.latency, a.id, b.latency, b.id, false); });
        QList<int> ids;
        for (const auto &p : ps) ids << p.id;
        QCOMPARE(ids, (QList<int>{4, 2, 5, 6, 3, 1}));
    }

    void descendingReversesLatencyButKeepsIdTies() {
        QVERIFY(LatencyLess(120, 9, 20, 1, true));
        QVERIFY(LatencyLess(120, 1, 120, 2, true));
        QVERIFY(!LatencyLess(120, 2, 120, 1, true));
    }
};

QTEST_APPLESS_MAIN(GroupSortTest)
#include "group_sort_test.moc"
