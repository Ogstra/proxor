#pragma once

// implement in mainwindow
namespace GroupSortMethod {
    enum GroupSortMethod {
        Raw,
        ByType,
        ByAddress,
        ByName,
        ByLatency,
        ById,
    };
}

struct GroupSortAction {
    GroupSortMethod::GroupSortMethod method = GroupSortMethod::Raw;
    bool save_sort = false;  // 保存到文件
    bool descending = false; // 默认升序，开这个就是降序
    bool scroll_to_started = false;
};

namespace GroupSortMethod {
    // Latency as a sort key: measured values first in ms order, then failed tests (-1), then untested (0).
    inline int LatencySortKey(int latency) {
        if (latency == 0) return 100000;
        if (latency < 0) return 99999;
        return latency;
    }

    // Strict weak ordering for std::sort: equal latencies keep a stable id order.
    inline bool LatencyLess(int latencyA, int idA, int latencyB, int idB, bool descending) {
        const int ka = LatencySortKey(latencyA), kb = LatencySortKey(latencyB);
        if (ka != kb) return descending ? ka > kb : ka < kb;
        return idA < idB;
    }
}
