#include "ProxorGui.hpp"
#include "PackageMode.hpp"
#include "fmt/Preset.hpp"

#include <QFile>
#include <QSaveFile>
#include <QDir>
#include <QApplication>
#include <QCoreApplication>
#include <QFileInfo>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSysInfo>
#include <QSettings>

#ifdef Q_OS_WIN
#include "sys/windows/guihelper.h"
#else
#ifdef Q_OS_LINUX
#include <sys/linux/LinuxCap.h>
#endif
#include <unistd.h>
#endif
#ifdef Q_OS_MACOS
#include <sys/types.h>
#include <sys/sysctl.h>
#endif

namespace ProxorGui_ConfigItem {

    // 添加关联
    void JsonStore::_add(configItem *item) {
        _map.insert(item->name, std::shared_ptr<configItem>(item));
    }

    QString JsonStore::_name(void *p) {
        for (const auto &_item: _map) {
            if (_item->ptr == p) return _item->name;
        }
        return {};
    }

    std::shared_ptr<configItem> JsonStore::_get(const QString &name) {
        // 直接 [] 会设置一个 nullptr ，所以先判断是否存在
        if (_map.contains(name)) {
            return _map[name];
        }
        return nullptr;
    }

    void JsonStore::_setValue(const QString &name, void *p) {
        auto item = _get(name);
        if (item == nullptr) return;

        switch (item->type) {
            case itemType::string:
                *(QString *) item->ptr = *(QString *) p;
                break;
            case itemType::boolean:
                *(bool *) item->ptr = *(bool *) p;
                break;
            case itemType::integer:
                *(int *) item->ptr = *(int *) p;
                break;
            case itemType::integer64:
                *(long long *) item->ptr = *(long long *) p;
                break;
            // others...
            case stringList:
            case integerList:
            case jsonStore:
                break;
        }
    }

    QJsonObject JsonStore::ToJson(const QStringList &without) {
        QJsonObject object;
        for (const auto &_item: _map) {
            auto item = _item.get();
            if (without.contains(item->name)) continue;
            switch (item->type) {
                case itemType::string:
                    // Allow Empty
                    if (!((QString *) item->ptr)->isEmpty()) {
                        object.insert(item->name, *(QString *) item->ptr);
                    }
                    break;
                case itemType::integer:
                    object.insert(item->name, *(int *) item->ptr);
                    break;
                case itemType::integer64:
                    object.insert(item->name, *(long long *) item->ptr);
                    break;
                case itemType::boolean:
                    object.insert(item->name, *(bool *) item->ptr);
                    break;
                case itemType::stringList:
                    object.insert(item->name, QList2QJsonArray<QString>(*(QList<QString> *) item->ptr));
                    break;
                case itemType::integerList:
                    object.insert(item->name, QList2QJsonArray<int>(*(QList<int> *) item->ptr));
                    break;
                case itemType::jsonStore:
                    // _add 时应关联对应 JsonStore 的指针
                    object.insert(item->name, ((JsonStore *) item->ptr)->ToJson());
                    break;
            }
        }
        return object;
    }

    QByteArray JsonStore::ToJsonBytes() {
        QJsonDocument document;
        document.setObject(ToJson());
        return document.toJson(save_control_compact ? QJsonDocument::Compact : QJsonDocument::Indented);
    }

    void JsonStore::FromJson(QJsonObject object) {
        for (const auto &key: object.keys()) {
            if (_map.count(key) == 0) {
                continue;
            }

            auto value = object[key];
            auto item = _map[key].get();

            if (item == nullptr)
                continue; // 故意忽略

            // 根据类型修改ptr的内容
            switch (item->type) {
                case itemType::string:
                    if (value.type() != QJsonValue::String) {
                        continue;
                    }
                    *(QString *) item->ptr = value.toString();
                    break;
                case itemType::integer:
                    if (value.type() != QJsonValue::Double) {
                        continue;
                    }
                    *(int *) item->ptr = value.toInt();
                    break;
                case itemType::integer64:
                    if (value.type() != QJsonValue::Double) {
                        continue;
                    }
                    *(long long *) item->ptr = value.toDouble();
                    break;
                case itemType::boolean:
                    if (value.type() != QJsonValue::Bool) {
                        continue;
                    }
                    *(bool *) item->ptr = value.toBool();
                    break;
                case itemType::stringList:
                    if (value.type() != QJsonValue::Array) {
                        continue;
                    }
                    *(QList<QString> *) item->ptr = QJsonArray2QListString(value.toArray());
                    break;
                case itemType::integerList:
                    if (value.type() != QJsonValue::Array) {
                        continue;
                    }
                    *(QList<int> *) item->ptr = QJsonArray2QListInt(value.toArray());
                    break;
                case itemType::jsonStore:
                    if (value.type() != QJsonValue::Object) {
                        continue;
                    }
                    ((JsonStore *) item->ptr)->FromJson(value.toObject());
                    break;
            }
        }

        if (callback_after_load != nullptr) callback_after_load();
    }

    void JsonStore::FromJsonBytes(const QByteArray &data) {
        QJsonParseError error{};
        auto document = QJsonDocument::fromJson(data, &error);

        if (error.error != error.NoError) {
            qDebug() << "QJsonParseError" << error.errorString();
            return;
        }

        FromJson(document.object());
    }

    bool JsonStore::Save() {
        if (callback_before_save != nullptr) callback_before_save();
        if (save_control_no_save) return false;

        auto save_content = ToJsonBytes();
        auto changed = last_save_content != save_content;
        last_save_content = save_content;

        // Written to a temporary file and renamed over the old one: a crash, power loss or full disk in the
        // middle of a save leaves the previous settings and profiles intact instead of a truncated file.
        QSaveFile file(fn);
        file.setDirectWriteFallback(true); // a target that cannot be replaced atomically is still written
        if (!file.open(QIODevice::WriteOnly) || file.write(save_content) != save_content.size() || !file.commit()) {
            qWarning() << "Could not save" << fn << file.errorString();
        }

        return changed;
    }

    bool JsonStore::Load() {
        QFile file;
        file.setFileName(fn);

        if (!file.exists() && !load_control_must) {
            return false;
        }

        bool ok = file.open(QIODevice::ReadOnly);
        if (!ok) {
            MessageBoxWarning("error", "can not open config " + fn + "\n" + file.errorString());
        } else {
            last_save_content = file.readAll();
            FromJsonBytes(last_save_content);
        }

        file.close();
        return ok;
    }

} // namespace ProxorGui_ConfigItem

namespace ProxorGui {

    DataStore *dataStore = new DataStore();

    namespace {
        QString NativeExecutableName(const QString &baseName) {
#ifdef Q_OS_WIN
            if (baseName.endsWith(".exe", Qt::CaseInsensitive) || baseName.endsWith(".old", Qt::CaseInsensitive)) {
                return baseName;
            }
            return baseName + ".exe";
#else
            return baseName;
#endif
        }
    } // namespace

    // datastore

    DataStore::DataStore() : JsonStore() {
        _add(new configItem("extraCore", dynamic_cast<JsonStore *>(extraCore), itemType::jsonStore));
        _add(new configItem("inbound_auth", dynamic_cast<JsonStore *>(inbound_auth), itemType::jsonStore));

        _add(new configItem("user_agent2", &user_agent, itemType::string));
        _add(new configItem("ua_include_cpu", &ua_include_cpu, itemType::boolean));
        _add(new configItem("ua_include_computer", &ua_include_computer, itemType::boolean));
        _add(new configItem("ua_include_username", &ua_include_username, itemType::boolean));
        _add(new configItem("ua_include_hwid", &ua_include_hwid, itemType::boolean));
#ifdef Q_OS_MACOS
        _add(new configItem("tray_icon_colored", &tray_icon_colored, itemType::boolean));
        _add(new configItem("tray_speed_view", &tray_speed_view, itemType::boolean));
#endif
        _add(new configItem("last_run_version", &last_run_version, itemType::string));
        _add(new configItem("test_url", &test_latency_url, itemType::string));
        _add(new configItem("test_url_dl", &test_download_url, itemType::string));
        _add(new configItem("test_dl_timeout", &test_download_timeout, itemType::integer));
        _add(new configItem("current_group", &current_group, itemType::integer));
        _add(new configItem("inbound_address", &inbound_address, itemType::string));
        _add(new configItem("inbound_socks_port", &inbound_socks_port, itemType::integer));
        _add(new configItem("log_level", &log_level, itemType::string));
        _add(new configItem("mux_protocol", &mux_protocol, itemType::string));
        _add(new configItem("mux_concurrency", &mux_concurrency, itemType::integer));
        _add(new configItem("mux_padding", &mux_padding, itemType::boolean));
        _add(new configItem("mux_default_on", &mux_default_on, itemType::boolean));
        _add(new configItem("traffic_loop_interval", &traffic_loop_interval, itemType::integer));
        _add(new configItem("test_concurrent", &test_concurrent, itemType::integer));
        _add(new configItem("ping_type", &ping_type, itemType::integer));
        _add(new configItem("theme", &theme, itemType::string));
        _add(new configItem("custom_inbound", &custom_inbound, itemType::string));
        _add(new configItem("custom_route", &custom_route_global, itemType::string));
        _add(new configItem("direct_site_rules", &direct_site_rules, itemType::string));
        _add(new configItem("direct_sites_migrated", &direct_sites_migrated, itemType::boolean));
        _add(new configItem("sub_use_proxy", &sub_use_proxy, itemType::boolean));
        _add(new configItem("remember_id", &remember_id, itemType::integer));
        _add(new configItem("remember_enable", &remember_enable, itemType::boolean));
        _add(new configItem("language", &language, itemType::integer));
        _add(new configItem("ui_language", &ui_language, itemType::string));
        _add(new configItem("spmode2", &remember_spmode, itemType::stringList));
        _add(new configItem("skip_cert", &skip_cert, itemType::boolean));
        _add(new configItem("hk_mw", &hotkey_mainwindow, itemType::string));
        _add(new configItem("hk_group", &hotkey_group, itemType::string));
        _add(new configItem("hk_route", &hotkey_route, itemType::string));
        _add(new configItem("hk_spmenu", &hotkey_system_proxy_menu, itemType::string));
        _add(new configItem("fakedns", &fake_dns, itemType::boolean));
        _add(new configItem("fakedns_migrated", &fake_dns_migrated, itemType::boolean));
        _add(new configItem("active_routing", &active_routing, itemType::string));
        _add(new configItem("mw_size", &mw_size, itemType::string));
        _add(new configItem("vpn_impl", &vpn_implementation, itemType::integer));
        _add(new configItem("vpn_mtu", &vpn_mtu, itemType::integer));
        _add(new configItem("vpn_ipv6", &vpn_ipv6, itemType::boolean));
        _add(new configItem("vpn_hide_console", &vpn_hide_console, itemType::boolean));
        _add(new configItem("vpn_strict_route", &vpn_strict_route, itemType::boolean));
        _add(new configItem("vpn_bypass_process", &vpn_rule_process, itemType::string));
        _add(new configItem("vpn_bypass_vpn_clients", &vpn_bypass_vpn_clients, itemType::boolean));
        _add(new configItem("vpn_bypass_cidr", &vpn_rule_cidr, itemType::string));
        _add(new configItem("vpn_rule_white", &vpn_rule_white, itemType::boolean));
        _add(new configItem("check_include_pre", &check_include_pre, itemType::boolean));
        _add(new configItem("sp_format", &system_proxy_format, itemType::string));
        _add(new configItem("sub_clear", &sub_clear, itemType::boolean));
        _add(new configItem("sub_insecure", &sub_insecure, itemType::boolean));
        _add(new configItem("import_custom_config", &import_custom_config, itemType::integer));
        _add(new configItem("sub_auto_update", &sub_auto_update, itemType::integer));
        _add(new configItem("sub_update_on_start", &sub_update_on_start, itemType::boolean));
        _add(new configItem("check_update_on_start", &check_update_on_start, itemType::boolean));
        _add(new configItem("log_ignore", &log_ignore, itemType::stringList));
        _add(new configItem("start_minimal", &start_minimal, itemType::boolean));
        _add(new configItem("max_log_line", &max_log_line, itemType::integer));
        _add(new configItem("splitter_state", &splitter_state, itemType::string));
        _add(new configItem("utlsFingerprint", &utlsFingerprint, itemType::string));
        _add(new configItem("core_box_clash_api", &core_box_clash_api, itemType::integer));
        _add(new configItem("core_box_clash_api_secret", &core_box_clash_api_secret, itemType::string));
        _add(new configItem("core_box_underlying_dns", &core_box_underlying_dns, itemType::string));
        _add(new configItem("core_enable_color", &core_enable_color, itemType::boolean));
        _add(new configItem("vpn_internal_tun", &vpn_internal_tun, itemType::boolean));
        _add(new configItem("ssid_on_demand_enabled", &ssid_on_demand_enabled, itemType::boolean));
        _add(new configItem("wifi_permission_prompted", &wifi_permission_prompted, itemType::boolean));
        _add(new configItem("local_network_prompted", &local_network_prompted, itemType::boolean));
        _add(new configItem("mac_service_offered", &mac_service_offered, itemType::boolean));
        _add(new configItem("ssid_trigger_list", &ssid_trigger_list, itemType::stringList));
        _add(new configItem("ssid_on_demand_profile_id", &ssid_on_demand_profile_id, itemType::integer));
        _add(new configItem("ssid_on_demand_profile_name", &ssid_on_demand_profile_name, itemType::string));
        _add(new configItem("ssid_on_demand_profile_type", &ssid_on_demand_profile_type, itemType::string));
        _add(new configItem("ssid_on_demand_profile_address", &ssid_on_demand_profile_address, itemType::string));
        _add(new configItem("ssid_on_demand_profile_port", &ssid_on_demand_profile_port, itemType::integer));
    }

    void DataStore::UpdateStartedId(int id) {
        started_id = id;
        bool save = false;
        if (remember_enable) {
            remember_id = id;
            save = true;
        } else if (remember_id >= 0) {
            remember_id = -1919;
            save = true;
        }
        if (save) {
            Save();
        }
    }

    QString DataStore::GetUserAgent(bool isDefault) const {
        if (!user_agent.isEmpty() && !isDefault) {
            return user_agent;
        }
        QString version = SubStrBefore(NKR_VERSION, "-");
        if (!version.contains(".")) version = "2.0";
        QString platform = QSysInfo::productType(); // "windows", "macos", "linux"
#ifdef Q_OS_MACOS
        // The panel's canonical OS name is "macOS"; capitalising productType() gave "Macos".
        platform = QStringLiteral("macOS");
#else
        // Capitalize first letter
        if (!platform.isEmpty()) platform[0] = platform[0].toUpper();
#endif
        return QStringLiteral("Proxor/%1/%2").arg(platform, version);
    }

    QString DataStore::GetHwid() const {
        if (!ua_include_hwid) return {};
#ifdef Q_OS_WIN
        QSettings hwReg("HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Cryptography", QSettings::NativeFormat);
        return hwReg.value("MachineGuid").toString();
#else
        // /etc/machine-id on Linux and the platform UUID on macOS: stable for the
        // installation and readable without privileges.
        return QString::fromLatin1(QSysInfo::machineUniqueId());
#endif
    }

    QString DataStore::GetDeviceModel() const {
#ifdef Q_OS_MACOS
        // Always the hardware model identifier (e.g. "Mac15,6"), which the panel resolves to a
        // marketing name by exact match. No computer name or username is appended, so
        // ua_include_computer / ua_include_username do not apply on macOS.
        size_t length = 0;
        if (sysctlbyname("hw.model", nullptr, &length, nullptr, 0) != 0 || length < 2) return {};
        QByteArray model(static_cast<qsizetype>(length), '\0');
        if (sysctlbyname("hw.model", model.data(), &length, nullptr, 0) != 0) return {};
        return QString::fromLatin1(model.constData()).trimmed();
#else
        // COMPUTERNAME and USERNAME are Windows environment names, so every other platform
        // reported neither. Each part also honours its own setting: the username switch had
        // no effect at all before, because both parts were gated on the computer one.
        QString computer;
        if (ua_include_computer) {
            computer = QString::fromLocal8Bit(qgetenv("COMPUTERNAME"));
            if (computer.isEmpty()) computer = QSysInfo::machineHostName();
        }
        QString user;
        if (ua_include_username) {
            for (const char *variable: {"USERNAME", "USER", "LOGNAME"}) {
                user = QString::fromLocal8Bit(qgetenv(variable));
                if (!user.isEmpty()) break;
            }
        }
        if (computer.isEmpty()) return user;
        return user.isEmpty() ? computer : computer + "/" + user;
#endif
    }

    QString DataStore::GetDeviceOS() {
#ifdef Q_OS_MACOS
        return QStringLiteral("macOS");
#else
        QString os = QSysInfo::productType();
        if (!os.isEmpty()) os[0] = os[0].toUpper();
        return os;
#endif
    }

    QString DataStore::GetOSVersion() {
        return QSysInfo::productVersion(); // "11", "10", etc.
    }

    QString DataStore::GetAppVersion() {
        QString v = SubStrBefore(NKR_VERSION, "-");
        if (!v.contains(".")) v = "2.0";
        return v;
    }

    // preset routing
    Routing::Routing(int preset) : JsonStore() {
        if (preset == 1) {
            // The core has no geoip/geosite databases (removed in sing-box 1.12), so the preset keeps
            // to what it can match: private and LAN addresses, plus a few telemetry domains.
            direct_ip = "geoip:private";
            direct_domain = "";
            proxy_ip = "";
            proxy_domain = "";
            block_ip = "";
            block_domain =
                "domain:appcenter.ms\n"
                "domain:firebase.io\n"
                "domain:crashlytics.com\n";
        }
        if (!Preset::SingBox::DomainStrategy.contains(domain_strategy)) domain_strategy = "";
        if (!Preset::SingBox::DomainStrategy.contains(outbound_domain_strategy)) outbound_domain_strategy = "";
        _add(new configItem("direct_ip", &this->direct_ip, itemType::string));
        _add(new configItem("direct_domain", &this->direct_domain, itemType::string));
        _add(new configItem("proxy_ip", &this->proxy_ip, itemType::string));
        _add(new configItem("proxy_domain", &this->proxy_domain, itemType::string));
        _add(new configItem("block_ip", &this->block_ip, itemType::string));
        _add(new configItem("block_domain", &this->block_domain, itemType::string));
        _add(new configItem("def_outbound", &this->def_outbound, itemType::string));
        _add(new configItem("custom", &this->custom, itemType::string));
        //
        _add(new configItem("remote_dns", &this->remote_dns, itemType::string));
        _add(new configItem("remote_dns_strategy", &this->remote_dns_strategy, itemType::string));
        _add(new configItem("direct_dns", &this->direct_dns, itemType::string));
        _add(new configItem("direct_dns_strategy", &this->direct_dns_strategy, itemType::string));
        _add(new configItem("domain_strategy", &this->domain_strategy, itemType::string));
        _add(new configItem("outbound_domain_strategy", &this->outbound_domain_strategy, itemType::string));
        _add(new configItem("dns_routing", &this->dns_routing, itemType::boolean));
        _add(new configItem("sniffing_mode", &this->sniffing_mode, itemType::integer));
        _add(new configItem("use_dns_object", &this->use_dns_object, itemType::boolean));
        _add(new configItem("dns_object", &this->dns_object, itemType::string));
        _add(new configItem("dns_final_out", &this->dns_final_out, itemType::string));
        _add(new configItem("hosts_mapping", &this->hosts_mapping, itemType::string));
    }

    QString Routing::DisplayRouting() const {
        return QStringLiteral("[Proxy] %1\n[Proxy] %2\n[Direct] %3\n[Direct] %4\n[Block] %5\n[Block] %6\n[Default Outbound] %7\n[DNS] %8")
            .arg(SplitLinesSkipSharp(proxy_domain).join(","), 10)
            .arg(SplitLinesSkipSharp(proxy_ip).join(","), 10)
            .arg(SplitLinesSkipSharp(direct_domain).join(","), 10)
            .arg(SplitLinesSkipSharp(direct_ip).join(","), 10)
            .arg(SplitLinesSkipSharp(block_domain).join(","), 10)
            .arg(SplitLinesSkipSharp(block_ip).join(","), 10)
            .arg(def_outbound)
            .arg(use_dns_object ? "DNS Object" : "Simple DNS");
    }

    QStringList Routing::List() {
        QDir dr(ROUTES_PREFIX);
        return dr.entryList(QDir::Files);
    }

    bool Routing::SetToActive(const QString &name) {
        ProxorGui::dataStore->routing = std::make_unique<Routing>();
        ProxorGui::dataStore->routing->load_control_must = true;
        ProxorGui::dataStore->routing->fn = ROUTES_PREFIX + name;
        auto ok = ProxorGui::dataStore->routing->Load();
        if (ok) {
            ProxorGui::dataStore->active_routing = name;
            ProxorGui::dataStore->Save();
        }
        return ok;
    }

    // NO default extra core

    ExtraCore::ExtraCore() : JsonStore() {
        _add(new configItem("core_map", &this->core_map, itemType::string));
    }

    QString ExtraCore::Get(const QString &id) const {
        auto obj = QString2QJsonObject(core_map);
        for (const auto &c: obj.keys()) {
            if (c == id) return obj[id].toString();
        }
        return "";
    }

    void ExtraCore::Set(const QString &id, const QString &path) {
        auto obj = QString2QJsonObject(core_map);
        obj[id] = path;
        core_map = QJsonObject2QString(obj, true);
    }

    void ExtraCore::Delete(const QString &id) {
        auto obj = QString2QJsonObject(core_map);
        obj.remove(id);
        core_map = QJsonObject2QString(obj, true);
    }

    InboundAuthorization::InboundAuthorization() : JsonStore() {
        _add(new configItem("user", &this->username, itemType::string));
        _add(new configItem("pass", &this->password, itemType::string));
    }

    bool InboundAuthorization::NeedAuth() const {
        return !username.trimmed().isEmpty() && !password.trimmed().isEmpty();
    }

    // System Utils

    QString PackageRootPath() {
#ifdef Q_OS_WIN
        const auto envRoot = qEnvironmentVariable("PROXOR_PACKAGE_ROOT");
        if (!envRoot.isEmpty()) {
            return QDir(envRoot).absolutePath();
        }

        auto appDir = QDir(QCoreApplication::applicationDirPath());
        if (appDir.dirName().compare("runtime", Qt::CaseInsensitive) == 0) {
            auto parentDir = appDir;
            if (parentDir.cdUp()) {
                if (parentDir.dirName().compare("config", Qt::CaseInsensitive) == 0) {
                    auto packageDir = parentDir;
                    if (packageDir.cdUp()) {
                        return packageDir.absolutePath();
                    }
                    return parentDir.absolutePath();
                }
                return parentDir.absolutePath();
            }
        }
        return appDir.absolutePath();
#else
        return QCoreApplication::applicationDirPath();
#endif
    }

    QString PackageFilePath(const QString &relativePath) {
        return QDir(PackageRootPath()).filePath(relativePath);
    }

    QString PackageExecutablePath(const QString &baseName) {
        return PackageFilePath(NativeExecutableName(baseName));
    }

    QString FindCoreAsset(const QString &name) {
        const auto search = CoreAssetSearchPaths(CurrentPackageMode(), PackageRootPath());
        for (const auto &dir: search) {
            if (dir.isEmpty()) continue;
            QFileInfo asset(dir + "/" + name);
            if (asset.exists()) {
                return asset.absoluteFilePath();
            }
        }
        return {};
    }

    QString FindProxorCoreRealPath() {
        auto fn = PackageExecutablePath("proxor_core");
        auto fi = QFileInfo(fn);
        if (fi.isSymLink()) return fi.symLinkTarget();
        return fn;
    }

    PackageMode CurrentPackageMode() {
        // Nothing can change the install channel while the process runs, and this is
        // called from FindCoreAsset on every asset lookup -- cache it once.
        static const PackageMode mode = [] {
            QString appImagePath;
            QString nativeChannelMarkerPath;
#ifdef Q_OS_LINUX
            appImagePath = qEnvironmentVariable("APPIMAGE");
            // The first form keeps a relocated prefix working; the second is the FHS
            // default that the deb/rpm/arch packages actually install to.
            const auto relocatedMarker =
                QDir(PackageRootPath()).filePath(QStringLiteral("../share/proxor/package-channel"));
            if (QFileInfo(relocatedMarker).isFile()) {
                nativeChannelMarkerPath = relocatedMarker;
            } else {
                nativeChannelMarkerPath = QStringLiteral("/usr/share/proxor/package-channel");
            }
#endif
#ifdef Q_OS_MACOS
            // macOS: the Homebrew cask or any other copy (release zip, local build); neither self-updates.
            return DetectMacPackageMode(QDir(QCoreApplication::applicationDirPath() + QStringLiteral("/../..")).absolutePath(),
                                        QDir::homePath(),
                                        {QStringLiteral("/opt/homebrew/Caskroom/proxor"), QStringLiteral("/usr/local/Caskroom/proxor")});
#endif
            return DetectPackageMode(PackageRootPath(), qEnvironmentVariable("FLATPAK_ID"),
                                      appImagePath, nativeChannelMarkerPath);
        }();
        return mode;
    }

    UpdaterLaunchProbe ProbeUpdaterLaunch() {
        QFileInfo updater(PackageExecutablePath("updater"));
        return {
            updater.exists(),
            updater.isExecutable(),
            QFileInfo(PackageRootPath()).isWritable(),
        };
    }

    bool UseInternalTun() {
#ifdef Q_OS_MACOS
        // macOS: the Tun instance runs in the root helper (two-process mode); the user core never runs as root.
        return false;
#endif
#ifdef Q_OS_LINUX
        if (IsFlatpak(CurrentPackageMode())) return false;
#endif
#ifdef Q_OS_LINUX
        // AppImage cannot add capabilities to its read-only core. It uses the
        // separate privileged compatibility process instead.
        if (qEnvironmentVariableIsSet("APPIMAGE")) return false;
#endif
        return dataStore->vpn_internal_tun;
    }

    short isAdminCache = -1;

    // IsAdmin 主要判断：有无权限启动 Tun
    bool IsAdmin() {
        if (isAdminCache >= 0) return isAdminCache;

        bool admin = false;
#ifdef Q_OS_WIN
        admin = Windows_IsInAdmin();
#else
#ifdef Q_OS_LINUX
        admin |= Linux_GetCapString(FindProxorCoreRealPath()).contains("cap_net_admin");
#endif
        admin |= geteuid() == 0;
#endif

        isAdminCache = admin;
        return admin;
    };

} // namespace ProxorGui
