// DO NOT INCLUDE THIS

namespace ProxorGui {

    class Routing : public JsonStore {
    public:
        QString direct_ip;
        QString direct_domain;
        QString proxy_ip;
        QString proxy_domain;
        QString block_ip;
        QString block_domain;
        QString def_outbound = "proxy";
        QString custom = "{\"rules\": []}";

        // DNS
        QString remote_dns = "https://dns.google/dns-query";
        QString remote_dns_strategy = "";
        QString direct_dns = "https://doh.pub/dns-query";
        QString direct_dns_strategy = "";
        bool dns_routing = true;
        bool use_dns_object = false;
        QString dns_object = "";
        QString dns_final_out = "proxy";
        QString hosts_mapping = "";

        // Misc
        QString domain_strategy = "AsIs";
        QString outbound_domain_strategy = "AsIs";
        int sniffing_mode = SniffingMode::FOR_ROUTING;

        explicit Routing(int preset = 0);

        [[nodiscard]] QString DisplayRouting() const;

        static QStringList List();

        static bool SetToActive(const QString &name);
    };

    class ExtraCore : public JsonStore {
    public:
        QString core_map;

        explicit ExtraCore();

        [[nodiscard]] QString Get(const QString &id) const;

        void Set(const QString &id, const QString &path);

        void Delete(const QString &id);
    };

    class InboundAuthorization : public JsonStore {
    public:
        QString username;
        QString password;

        InboundAuthorization();

        [[nodiscard]] bool NeedAuth() const;
    };

    class DataStore : public JsonStore {
    public:
        // Running

        QString core_token;
        int core_port = 19810;
        int started_id = -1919;
        bool core_running = false;
        bool prepare_exit = false;
        bool spmode_vpn = false;
        bool spmode_system_proxy = false;
        bool need_keep_vpn_off = false;
        QString appdataDir = "";
        QStringList ignoreConnTag = {};

        std::unique_ptr<Routing> routing;
        int imported_count = 0;
        bool refreshing_group_list = false;
        bool refreshing_group = false;
        int resolve_count = 0;

        // Flags
        bool flag_use_appdata = false;
        bool flag_many = false;
        bool flag_tray = false;
        bool flag_debug = false;
        bool flag_restart_tun_on = false;
        bool flag_reorder = false;

        // Saved

        // Misc
        QString last_run_version = "";
        QString log_level = "info";
        QString test_latency_url = "https://www.gstatic.com/generate_204";
        QString test_download_url = "https://sao-br-ping.vultr.com/vultr.com.100MB.bin";
        int test_download_timeout = 30;
        int test_concurrent = 5;
        int ping_type = 0; // 0=TCP, 1=ICMP, 2=HEAD
        bool old_share_link_format = true;
        int traffic_loop_interval = 1000;
        bool connection_statistics = true;
        int current_group = 0; // group id
        QString mux_protocol = "h2mux";
        bool mux_padding = false;
        int mux_concurrency = 8;
        bool mux_default_on = false;
        QString theme = "System";
        int language = 0; // legacy, unused
        QString ui_language = ""; // "" = follow the system, otherwise a ProxorI18n code ("en", "ru", ...)
        QString mw_size = "";
        bool check_include_pre = false;
        QString system_proxy_format = "";
        QStringList log_ignore = {};
        bool start_minimal = false;
        int max_log_line = 200;
        QString splitter_state = "";
#ifdef Q_OS_MACOS
        // Menu-bar icon: true = the status-colored icon, false = monochrome template glyph that
        // macOS tints for light/dark menu bars. Monochrome by default, like other menu-bar apps.
        bool tray_icon_colored = false;
        bool tray_speed_view = false; // macOS: live upload/download speed next to the menu bar icon
#endif

        // Subscription
        QString user_agent = ""; // set at main.cpp
        bool ua_include_cpu = true;
        bool ua_include_computer = true;
        bool ua_include_username = true;
        bool ua_include_hwid = true;
        bool sub_use_proxy = false;
        bool sub_clear = false;
        bool sub_insecure = true;
        int import_custom_config = 0; // sub/ImportedCustomConfig.hpp: 0 remove, 1 ask, 2 keep
        int sub_auto_update = 30;
        bool sub_update_on_start = false;
        bool check_update_on_start = true;

        // Security
        bool skip_cert = false;
        QString utlsFingerprint = "";

        // Remember
        QStringList remember_spmode = {"vpn"};
        int remember_id = -1919;
#ifdef Q_OS_MACOS
        // Reopening Proxor after quitting from the menu bar brings the connection back, like other VPN apps.
        bool remember_enable = true;
#else
        bool remember_enable = false;
#endif

        // On-demand WiFi SSID
        bool ssid_on_demand_enabled = false;
        bool local_network_prompted = false; // macOS: the native Local Network prompt was triggered at first start
        bool mac_service_offered = false; // macOS: the Proxor service install was offered once at first start
        bool wifi_permission_prompted = false; // macOS: the one-time Location explanation shown at first start
        QStringList ssid_trigger_list = {};
        int ssid_on_demand_profile_id = -1919;
        QString ssid_on_demand_profile_name = "";
        QString ssid_on_demand_profile_type = "";
        QString ssid_on_demand_profile_address = "";
        int ssid_on_demand_profile_port = 0;

        // Socks & HTTP Inbound
        QString inbound_address = "127.0.0.1";
        int inbound_socks_port = 2080; // or Mixed
        InboundAuthorization *inbound_auth = new InboundAuthorization;
        QString custom_inbound = "{\"inbounds\": []}";

        // Routing
        QString custom_route_global = "{\"rules\": []}";
        QString active_routing = "Default";
        // Direct site rules: JSON array of {"sites":[],"groups":[],"profiles":[]}.
        // Each rule's sites are applied as direct/bypass for the targeted subscription groups and/or profiles.
        QString direct_site_rules = "[]";
        bool direct_sites_migrated = false; // one-time migration: moves Group::subscription_direct_sites into direct_site_rules

        // VPN
        bool fake_dns = true;
        bool fake_dns_migrated = false; // one-time migration: forces fake_dns=true for pre-1.2.3 installs
        bool vpn_internal_tun = true;
        int vpn_implementation = 0;
        int vpn_mtu = 9000;
#ifdef Q_OS_MACOS
        // Capture IPv6 too: with only an IPv4 TUN address, IPv6 traffic bypasses the tunnel on macOS.
        bool vpn_ipv6 = true;
#elif defined(Q_OS_LINUX)
        // Same leak on Linux (auto_route adds no IPv6 routes without an IPv6 TUN address). ConfigBuilder
        // drops the IPv6 address when the kernel has IPv6 disabled (ProxorPlatform::EffectiveTunIpv6).
        bool vpn_ipv6 = true;
#else
        bool vpn_ipv6 = false;
#endif
        bool vpn_hide_console = true;
        bool vpn_strict_route = false;
        bool vpn_rule_white = false;
        bool vpn_bypass_vpn_clients = true; // Tun: WireGuard, OpenVPN and Tailscale processes go direct; off sends them through the proxy
        QString vpn_rule_process = "";
        QString vpn_rule_cidr = "";

        // Hotkey
        QString hotkey_mainwindow = "";
        QString hotkey_group = "";
        QString hotkey_route = "";
        QString hotkey_system_proxy_menu = "";

        // Core
        int core_box_clash_api = -9090;
        QString core_box_clash_api_secret = "";
        QString core_box_underlying_dns = "";
        bool core_enable_color = true;

        // Other Core
        ExtraCore *extraCore = new ExtraCore;

        // Methods

        DataStore();

        void UpdateStartedId(int id);

        QString GetUserAgent(bool isDefault = false) const;

        QString GetHwid() const;
        QString GetDeviceModel() const;
        static QString GetDeviceOS();
        static QString GetOSVersion();
        static QString GetAppVersion();
    };

    extern DataStore *dataStore;

} // namespace ProxorGui
