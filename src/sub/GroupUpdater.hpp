#pragma once

#include "db/Database.hpp"

namespace ProxorGui_sub {
    class RawUpdater {
    public:
        void updateClash(const QString &str);

        void update(const QString &str);

        int gid_add_to = -1; // 导入到指定组 -1 为当前选中组

        // Profiles are collected first and saved by commit(), so a question about them comes before
        // anything of the import is stored.
        void add(const std::shared_ptr<ProxorGui::ProxyEntity> &ent);
        void commit();

        // Imported profiles that carry their own core config (true: it replaces the whole config).
        QList<QPair<std::shared_ptr<ProxorGui::ProxyEntity>, bool>> customConfig;
        // Applies Settings > Subscriptions to them; source names the subscription in the question.
        void resolveCustomConfig(const QString &source);

        QList<std::shared_ptr<ProxorGui::ProxyEntity>> updated_order; // 新增的配置，按照导入时处理的先后排序
    };

    class GroupUpdater : public QObject {
        Q_OBJECT

    public:
        void AsyncUpdate(const QString &str, int _sub_gid = -1, const std::function<void()> &finish = nullptr);

        void Update(const QString &_str, int _sub_gid = -1, bool _not_sub_as_url = false);

    signals:

        void asyncUpdateCallback(int gid);
    };

    extern GroupUpdater *groupUpdater;
} // namespace ProxorGui_sub

// 更新所有订阅 关闭分组窗口时 更新动作继续执行
void UI_update_all_groups(bool onlyAllowed = false);
void UI_update_due_groups_on_start();
void UI_update_due_groups_on_timer();
bool UI_has_scheduled_subscription_updates();
bool UI_subscription_updates_running();
bool UI_has_due_subscription_updates(); // any group UI_update_due_groups_on_timer() would update right now
