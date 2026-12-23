#include "db/ConfigBuilder.hpp"
#include "db/Database.hpp"
#include "fmt/includes.h"
#include "fmt/Preset.hpp"
#include "platform/AutoBypass.hpp"
#include "platform/LocalNetworksApp.hpp"
#include "platform/TunAddress.hpp"
#include "sys/LogFile.hpp"
#include "sys/WifiMonitor.hpp"

#include <QApplication>
#include <QFile>
#include <QFileInfo>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QUrl>

#define BOX_UNDERLYING_DNS dataStore->core_box_underlying_dns.isEmpty() ? "local" : dataStore->core_box_underlying_dns

namespace ProxorGui {

    QStringList externalCorePrograms(const std::shared_ptr<BuildConfigResult> &result) {
        QStringList programs;
        for (const auto &extR: result->extRs) {
            auto p = extR->program.trimmed();
            if (p.isEmpty()) continue;
            if (QFileInfo(p).isRelative() && (p.contains('/') || p.contains('\\'))) {
                p = QFileInfo(p).absoluteFilePath();
            }
            programs << p;
        }
        return programs;
    }

    QString genTunName() {
        auto tun_name = "proxor-tun";
#ifdef Q_OS_MACOS
        tun_name = "utun9";
#endif
        return tun_name;
    }

    void MergeJson(QJsonObject &dst, const QJsonObject &src) {
        // 合并
        if (src.isEmpty()) return;
        for (const auto &key: src.keys()) {
            auto v_src = src[key];
            if (dst.contains(key)) {
                auto v_dst = dst[key];
                if (v_src.isObject() && v_dst.isObject()) { // isObject 则合并？
                    auto v_src_obj = v_src.toObject();
                    auto v_dst_obj = v_dst.toObject();
                    MergeJson(v_dst_obj, v_src_obj);
                    dst[key] = v_dst_obj;
                } else {
                    dst[key] = v_src;
                }
            } else if (v_src.isArray()) {
                if (key.startsWith("+")) {
                    auto key2 = SubStrAfter(key, "+");
                    auto v_dst = dst[key2];
                    auto v_src_arr = v_src.toArray();
                    auto v_dst_arr = v_dst.toArray();
                    QJSONARRAY_ADD(v_src_arr, v_dst_arr)
                    dst[key2] = v_src_arr;
                } else if (key.endsWith("+")) {
                    auto key2 = SubStrBefore(key, "+");
                    auto v_dst = dst[key2];
                    auto v_src_arr = v_src.toArray();
                    auto v_dst_arr = v_dst.toArray();
                    QJSONARRAY_ADD(v_dst_arr, v_src_arr)
                    dst[key2] = v_dst_arr;
                } else {
                    dst[key] = v_src;
                }
            } else {
                dst[key] = v_src;
            }
        }
    }

    QJsonArray BuildTunAddressArray(bool includeIPv6) {
        QJsonArray addresses;
        for (const auto &address : ProxorPlatform::TunAddresses(includeIPv6)) addresses += address;
        return addresses;
    }

    // The user's IPv6 setting, minus the case where the Linux kernel cannot give the Tun interface an IPv6
    // address (sing-tun aborts Tun start on that error). Other OSes: the setting unchanged.
    bool TunIncludesIpv6() {
        const auto os = ProxorPlatform::CompiledHostOs();
        const auto state = os == ProxorPlatform::HostOs::Linux ? ProxorPlatform::ReadIpv6KernelState(QStringLiteral("/"))
                                                               : ProxorPlatform::Ipv6KernelState::Unknown;
        const bool effective = ProxorPlatform::EffectiveTunIpv6(os, dataStore->vpn_ipv6, state);
        if (dataStore->vpn_ipv6 && !effective) ProxorGui_log::WriteDiagnostic(ProxorPlatform::TunIpv6DroppedNotice());
        return effective;
    }

    QJsonArray BuildSshRouteExclusions() {
        const auto fields = qEnvironmentVariable("SSH_CONNECTION").simplified().split(' ', Qt::SkipEmptyParts);
        if (fields.isEmpty()) return {};

        const QHostAddress clientAddress(fields.first());
        if (clientAddress.protocol() == QAbstractSocket::IPv4Protocol)
            return QJsonArray{clientAddress.toString() + "/32"};
        if (clientAddress.protocol() == QAbstractSocket::IPv6Protocol)
            return QJsonArray{clientAddress.toString() + "/128"};
        return {};
    }

    QJsonArray BuildTunRouteExclusions() {
        QJsonArray exclusions{
            "100.64.0.0/10",   // carrier-grade NAT, commonly used by Tailscale/WireGuard
            "169.254.0.0/16",  // IPv4 link-local
            "fc00::/7",        // IPv6 unique local
            "fe80::/10",       // IPv6 link-local
        };
        // Only the private networks this machine is attached to stay local. Other private ranges, for
        // example 10.10.10.0/24 behind the proxy server, go through the tunnel.
        const auto attached = ProxorPlatform::CurrentPrivateNetworks();
        for (const auto &cidr : attached) exclusions += cidr;
        ProxorGui_log::WriteDiagnostic(QStringLiteral("Tun: local networks kept out of the tunnel: %1")
                                           .arg(attached.isEmpty() ? QStringLiteral("(none)") : attached.join(QStringLiteral(", "))));
        for (const auto &route : BuildSshRouteExclusions()) exclusions += route;
        return exclusions;
    }

    QString QJsonArray2QStringCompact(const QJsonArray &array) {
        return QString::fromUtf8(QJsonDocument(array).toJson(QJsonDocument::Compact));
    }

    QString TrimIpv6Brackets(QString value) {
        if (value.startsWith('[') && value.endsWith(']')) {
            value = value.mid(1, value.length() - 2);
        }
        return value;
    }

    void ParseDnsServerHostPort(const QString &input, QString &server, int &port) {
        server = input.trimmed();
        port = -1;

        if (server.startsWith('[')) {
            auto closing = server.indexOf(']');
            if (closing > 0) {
                const auto host = server.left(closing + 1);
                const auto suffix = server.mid(closing + 1);
                if (suffix.startsWith(':')) {
                    bool ok = false;
                    const auto parsedPort = suffix.mid(1).toInt(&ok);
                    if (ok) {
                        port = parsedPort;
                        server = host;
                    }
                }
            }
        } else if (server.count(':') == 1) {
            const auto colon = server.lastIndexOf(':');
            bool ok = false;
            const auto parsedPort = server.mid(colon + 1).toInt(&ok);
            if (ok) {
                port = parsedPort;
                server = server.left(colon);
            }
        }

        server = TrimIpv6Brackets(server);
    }

    QJsonObject BuildTypedDnsServer(const QString &tag, QString address, const QString &detour = {}, const QString &strategy = {}) {
        QJsonObject dnsServer;
        address = address.trimmed();

        if (!tag.isEmpty()) dnsServer["tag"] = tag;
        // A typed DNS server has no strategy field (sing-box rejects the whole config); the strategy is
        // set on the DNS rules that pick this server, see BuildConfigSingBox.
        Q_UNUSED(strategy)

        if (address.compare("local", Qt::CaseInsensitive) == 0) {
            dnsServer["type"] = "local";
            return dnsServer;
        }

        if (address.compare("fakeip", Qt::CaseInsensitive) == 0) {
            dnsServer["type"] = "fakeip";
            dnsServer["inet4_range"] = "198.18.0.0/15";
            dnsServer["inet6_range"] = "fc00::/18";
            return dnsServer;
        }

        if (address.startsWith("rcode://", Qt::CaseInsensitive)) {
            dnsServer["address"] = address;
            if (!detour.isEmpty()) dnsServer["detour"] = detour;
            return dnsServer;
        }

        QString scheme = "udp";
        QString server;
        QString path;
        int port = -1;

        if (address.contains("://")) {
            const QUrl url(address);
            scheme = url.scheme().toLower();
            server = TrimIpv6Brackets(url.host(QUrl::FullyDecoded));
            port = url.port(-1);
            path = url.path();
            if (server.isEmpty()) {
                server = TrimIpv6Brackets(url.authority());
            }
        } else {
            ParseDnsServerHostPort(address, server, port);
        }

        if (scheme == "http3") scheme = "h3";
        if (scheme != "udp" && scheme != "tcp" && scheme != "tls" && scheme != "https" && scheme != "quic" && scheme != "h3") {
            scheme = "udp";
        }

        dnsServer["type"] = scheme;
        dnsServer["server"] = server;
        if (port > 0) dnsServer["server_port"] = port;
        if (scheme == "https" || scheme == "h3") {
            dnsServer["path"] = (path.isEmpty() || path == "/") ? "/dns-query" : path;
        }
        if (tag != "dns-local" && !server.isEmpty() && !IsIpAddress(server)) {
            dnsServer["domain_resolver"] = "dns-local";
        }
        if (!detour.isEmpty()) dnsServer["detour"] = detour;

        return dnsServer;
    }

    // Common

    std::shared_ptr<BuildConfigResult> BuildConfig(const std::shared_ptr<ProxyEntity> &ent, bool forTest, bool forExport) {
        auto result = std::make_shared<BuildConfigResult>();
        auto status = std::make_shared<BuildConfigStatus>();
        status->ent = ent;
        status->result = result;
        status->forTest = forTest;
        status->forExport = forExport;

        auto customBean = dynamic_cast<ProxorGui_fmt::CustomBean *>(ent->bean.get());
        if (customBean != nullptr && customBean->core == "internal-full") {
            result->coreConfig = QString2QJsonObject(customBean->config_simple);
        } else {
            BuildConfigSingBox(status);
        }

        // apply custom config
        MergeJson(result->coreConfig, QString2QJsonObject(ent->bean->custom_config));

        return result;
    }

    QString BuildChain(int chainId, const std::shared_ptr<BuildConfigStatus> &status) {
        auto group = profileManager->GetGroup(status->ent->gid);
        if (group == nullptr) {
            status->result->error = QObject::tr("This profile is not in any group, your data may be corrupted.");
            return {};
        }

        auto resolveChain = [=](const std::shared_ptr<ProxyEntity> &ent) {
            QList<std::shared_ptr<ProxyEntity>> resolved;
            if (ent->type == "chain") {
                auto list = ent->ChainBean()->list;
                std::reverse(std::begin(list), std::end(list));
                for (auto id: list) {
                    resolved += profileManager->GetProfile(id);
                    if (resolved.last() == nullptr) {
                        status->result->error = QStringLiteral("chain missing ent: %1").arg(id);
                        break;
                    }
                    if (resolved.last()->type == "chain") {
                        status->result->error = QStringLiteral("chain in chain is not allowed: %1").arg(id);
                        break;
                    }
                }
            } else {
                resolved += ent;
            };
            return resolved;
        };

        // Make list
        auto ents = resolveChain(status->ent);
        if (!status->result->error.isEmpty()) return {};

        if (group->front_proxy_id >= 0) {
            auto fEnt = profileManager->GetProfile(group->front_proxy_id);
            if (fEnt == nullptr) {
                status->result->error = QStringLiteral("front proxy ent not found.");
                return {};
            }
            ents += resolveChain(fEnt);
            if (!status->result->error.isEmpty()) return {};
        }

        // BuildChain
        QString chainTagOut = BuildChainInternal(0, ents, status);

        // Chain ent traffic stat
        if (ents.length() > 1) {
            status->ent->traffic_data->id = status->ent->id;
            status->ent->traffic_data->tag = chainTagOut.toStdString();
            status->result->outboundStats += status->ent->traffic_data;
        }

        return chainTagOut;
    }

#define DOMAIN_USER_RULE                                                             \
    for (const auto &line: SplitLinesSkipSharp(dataStore->routing->proxy_domain)) {  \
        if (dataStore->routing->dns_routing) status->domainListDNSRemote += line;    \
        status->domainListRemote += line;                                            \
    }                                                                                \
    for (const auto &line: SplitLinesSkipSharp(dataStore->routing->direct_domain)) { \
        if (dataStore->routing->dns_routing) status->domainListDNSDirect += line;    \
        status->domainListDirect += line;                                            \
    }                                                                                \
    for (const auto &line: SplitLinesSkipSharp(dataStore->routing->block_domain)) {  \
        status->domainListBlock += line;                                             \
    }

#define IP_USER_RULE                                                             \
    for (const auto &line: SplitLinesSkipSharp(dataStore->routing->block_ip)) {  \
        status->ipListBlock += line;                                             \
    }                                                                            \
    for (const auto &line: SplitLinesSkipSharp(dataStore->routing->proxy_ip)) {  \
        status->ipListRemote += line;                                            \
    }                                                                            \
    for (const auto &line: SplitLinesSkipSharp(dataStore->routing->direct_ip)) { \
        status->ipListDirect += line;                                            \
    }

    QString BuildChainInternal(int chainId, const QList<std::shared_ptr<ProxyEntity>> &ents,
                               const std::shared_ptr<BuildConfigStatus> &status) {
        QString chainTag = "c-" + Int2String(chainId);
        QString chainTagOut;
        bool muxApplied = false;

        QString pastTag;
        int pastExternalStat = 0;
        int index = 0;

        for (const auto &ent: ents) {
            // tagOut: v2ray outbound tag for a profile
            // profile2 (in) (global)   tag g-(id)
            // profile1                 tag (chainTag)-(id)
            // profile0 (out)           tag (chainTag)-(id) / single: chainTag=g-(id)
            auto tagOut = chainTag + "-" + Int2String(ent->id);

            // needGlobal: can only contain one?
            bool needGlobal = false;

            // first profile set as global
            auto isFirstProfile = index == ents.length() - 1;
            if (isFirstProfile) {
                needGlobal = true;
                tagOut = "g-" + Int2String(ent->id);
            }

            // last profile set as "proxy"
            if (chainId == 0 && index == 0) {
                needGlobal = false;
                tagOut = "proxy";
            }

            // ignoreConnTag
            if (index != 0) {
                status->result->ignoreConnTag << tagOut;
            }

            if (needGlobal) {
                if (status->globalProfiles.contains(ent->id)) {
                    continue;
                }
                status->globalProfiles += ent->id;
            }

            if (index > 0) {
                // chain rules: past
                if (pastExternalStat == 0) {
                    auto replaced = status->outbounds.last().toObject();
                    replaced["detour"] = tagOut;
                    status->outbounds.removeLast();
                    status->outbounds += replaced;
                } else {
                    status->routingRules += QJsonObject{
                        {"inbound", QJsonArray{pastTag + "-mapping"}},
                        {"outbound", tagOut},
                    };
                }
            } else {
                // index == 0 means last profile in chain / not chain
                chainTagOut = tagOut;
                status->result->outboundStat = ent->traffic_data;
            }

            // chain rules: this
            auto ext_mapping_port = 0;
            auto ext_socks_port = 0;
            auto thisExternalStat = ent->bean->NeedExternal(isFirstProfile);
            if (thisExternalStat < 0) {
                status->result->error = QObject::tr("This configuration cannot be set automatically, please try another.");
                return {};
            }

            // determine port
            if (thisExternalStat > 0) {
                if (ent->type == "custom") {
                    auto bean = ent->CustomBean();
                    if (IsValidPort(bean->mapping_port)) {
                        ext_mapping_port = bean->mapping_port;
                    } else {
                        ext_mapping_port = MkPort();
                    }
                    if (IsValidPort(bean->socks_port)) {
                        ext_socks_port = bean->socks_port;
                    } else {
                        ext_socks_port = MkPort();
                    }
                } else {
                    ext_mapping_port = MkPort();
                    ext_socks_port = MkPort();
                }
            }
            if (thisExternalStat == 2) dataStore->need_keep_vpn_off = true;
            if (thisExternalStat == 1) {
                // mapping
                status->inbounds += QJsonObject{
                    {"type", "direct"},
                    {"tag", tagOut + "-mapping"},
                    {"listen", "127.0.0.1"},
                    {"listen_port", ext_mapping_port},
                    {"override_address", ent->bean->serverAddress},
                    {"override_port", ent->bean->serverPort},
                };
                // no chain rule and not outbound, so need to set to direct
                if (isFirstProfile) {
                    status->routingRules += QJsonObject{
                        {"inbound", QJsonArray{tagOut + "-mapping"}},
                        {"outbound", "direct"},
                    };
                }
            }

            // Outbound

            QJsonObject outbound;
            auto stream = GetStreamSettings(ent->bean.get());

            if (thisExternalStat > 0) {
                auto extR = ent->bean->BuildExternal(ext_mapping_port, ext_socks_port, thisExternalStat);
                if (extR.program.isEmpty()) {
                    status->result->error = QObject::tr("Core not found: %1").arg(ent->bean->DisplayCoreType());
                    return {};
                }
                if (!extR.error.isEmpty()) { // rejected
                    status->result->error = extR.error;
                    return {};
                }
                extR.tag = ent->bean->DisplayType();
                status->result->extRs.emplace_back(std::make_shared<ProxorGui_fmt::ExternalBuildResult>(extR));

                // SOCKS OUTBOUND
                outbound["type"] = "socks";
                outbound["server"] = "127.0.0.1";
                outbound["server_port"] = ext_socks_port;
            } else {
                const auto coreR = ent->bean->BuildCoreObjSingBox();
                if (coreR.outbound.isEmpty()) {
                    status->result->error = "unsupported outbound";
                    return {};
                }
                if (!coreR.error.isEmpty()) { // rejected
                    status->result->error = coreR.error;
                    return {};
                }
                outbound = coreR.outbound;
            }

            // outbound misc
            outbound["tag"] = tagOut;
            ent->traffic_data->id = ent->id;
            ent->traffic_data->tag = tagOut.toStdString();
            status->result->outboundStats += ent->traffic_data;

            // mux common
            auto needMux = ent->type == "vmess" || ent->type == "trojan" || ent->type == "vless";
            needMux &= dataStore->mux_concurrency > 0;

            if (stream != nullptr) {
                if (stream->network == "grpc" || stream->network == "quic" || (stream->network == "http" && stream->security == "tls")) {
                    needMux = false;
                }
                if (stream->multiplex_status == 0) {
                    if (!dataStore->mux_default_on) needMux = false;
                } else if (stream->multiplex_status == 1) {
                    needMux = true;
                } else if (stream->multiplex_status == 2) {
                    needMux = false;
                }
            }
            // The other outbounds have no "multiplex" field and the core rejects the config; "apply to group"
            // can still turn it on for them.
            if (ent->type != "vmess" && ent->type != "trojan" && ent->type != "vless" && ent->type != "shadowsocks") {
                needMux = false;
            }
            if (ent->type == "vless" && outbound["flow"] != "") {
                needMux = false;
            }

            // common
            // apply domain_strategy: sing-box 1.12 moved it from the outbound into domain_resolver (the legacy
            // field goes away in 1.14). Without a strategy route.default_domain_resolver applies.
            if (!dataStore->routing->outbound_domain_strategy.isEmpty()) {
                outbound["domain_resolver"] = QJsonObject{{"server", "dns-direct"},
                                                          {"strategy", dataStore->routing->outbound_domain_strategy}};
            }
            // apply mux
            if (!muxApplied && needMux) {
                auto muxObj = QJsonObject{
                    {"enabled", true},
                    {"protocol", dataStore->mux_protocol},
                    {"padding", dataStore->mux_padding},
                    {"max_streams", dataStore->mux_concurrency},
                };
                outbound["multiplex"] = muxObj;
                muxApplied = true;
            }

            // apply custom outbound settings
            MergeJson(outbound, QString2QJsonObject(ent->bean->custom_outbound));

            // Bypass Lookup for the first profile
            auto serverAddress = ent->bean->serverAddress;

            auto customBean = dynamic_cast<ProxorGui_fmt::CustomBean *>(ent->bean.get());
            if (customBean != nullptr && customBean->core == "internal") {
                auto server = QString2QJsonObject(customBean->config_simple)["server"].toString();
                if (!server.isEmpty()) serverAddress = server;
            }

            if (!IsIpAddress(serverAddress)) {
                status->domainListDNSDirect += "full:" + serverAddress;
            }

            status->outbounds += outbound;
            pastTag = tagOut;
            pastExternalStat = thisExternalStat;
            index++;
        }

        return chainTagOut;
    }

    // SingBox

    void BuildConfigSingBox(const std::shared_ptr<BuildConfigStatus> &status) {
        // One decision (and at most one diagnostic line) per config build, shared by tun-in and the reject rule.
        int tunIpv6Cache = -1;
        const auto tunIpv6 = [&tunIpv6Cache]() {
            if (tunIpv6Cache < 0) tunIpv6Cache = TunIncludesIpv6() ? 1 : 0;
            return tunIpv6Cache == 1;
        };
        // Log
        status->result->coreConfig["log"] = QJsonObject{{"level", dataStore->log_level}};

        // Inbounds

        // mixed-in
        if (IsValidPort(dataStore->inbound_socks_port) && !status->forTest) {
            QJsonObject inboundObj;
            inboundObj["tag"] = "mixed-in";
            inboundObj["type"] = "mixed";
            inboundObj["listen"] = dataStore->inbound_address;
            inboundObj["listen_port"] = dataStore->inbound_socks_port;
            if (dataStore->inbound_auth->NeedAuth()) {
                inboundObj["users"] = QJsonArray{
                    QJsonObject{
                        {"username", dataStore->inbound_auth->username},
                        {"password", dataStore->inbound_auth->password},
                    },
                };
            }
            status->inbounds += inboundObj;
        }

        // tun-in
        if (UseInternalTun() && dataStore->spmode_vpn && !status->forTest) {
            QJsonObject inboundObj;
            inboundObj["tag"] = "tun-in";
            inboundObj["type"] = "tun";
            inboundObj["interface_name"] = genTunName();
            inboundObj["auto_route"] = true;
            inboundObj["endpoint_independent_nat"] = true;
            inboundObj["mtu"] = dataStore->vpn_mtu;
            inboundObj["stack"] = Preset::SingBox::VpnImplementation.value(dataStore->vpn_implementation);
            inboundObj["strict_route"] = dataStore->vpn_strict_route;
            inboundObj["address"] = BuildTunAddressArray(tunIpv6());
            auto routeExclusions = BuildTunRouteExclusions();
#ifdef Q_OS_WIN
            // Exclude Windows NCSI/NLA probe destinations from the TUN default route so they
            // travel over the real underlying adapter. Without this, Windows Network Location
            // Awareness marks the TUN network "No internet" (globe icon) because its HTTP/DNS
            // connectivity probes fail through the tunnel, and then shows an Ethernet icon
            // (wintun registers as Ethernet media type) instead of the real WiFi icon.
            routeExclusions += "13.107.4.52/32";    // www.msftconnecttest.com — primary NCSI HTTP probe
            routeExclusions += "23.103.160.10/32";  // legacy NCSI probe target
            routeExclusions += "131.107.255.255/32"; // dns.msftncsi.com — expected NCSI DNS answer IP
#endif
            if (!routeExclusions.isEmpty()) inboundObj["route_exclude_address"] = routeExclusions;
            status->inbounds += inboundObj;
        }

        // Outbounds
        auto tagProxy = BuildChain(0, status);
        if (!status->result->error.isEmpty()) return;

        // direct & bypass
        status->outbounds += QJsonObject{
            {"type", "direct"},
            {"tag", "direct"},
        };
        status->outbounds += QJsonObject{
            {"type", "direct"},
            {"tag", "bypass"},
        };

        // custom inbound
        if (!status->forTest) QJSONARRAY_ADD(status->inbounds, QString2QJsonObject(dataStore->custom_inbound)["inbounds"].toArray())

        status->result->coreConfig.insert("inbounds", status->inbounds);
        status->result->coreConfig.insert("outbounds", status->outbounds);

        // user rule
        if (!status->forTest) {
            DOMAIN_USER_RULE
            IP_USER_RULE
            // Subscription-delivered direct sites (via the `routing` subscription parameter).
            const auto group = profileManager->GetGroup(status->ent->gid);
            if (group != nullptr) {
                for (const auto &site: group->subscription_direct_sites) {
                    status->domainListDNSDirect += site;
                    status->domainListDirect += site;
                }
            }
            // User-defined direct site rules, targeted by subscription group and/or profile.
            const auto directRules = QJsonDocument::fromJson(dataStore->direct_site_rules.toUtf8()).array();
            for (const auto &rv: directRules) {
                const auto rule = rv.toObject();
                bool applies = false;
                for (const auto &g: rule.value("groups").toArray()) {
                    if (g.toInt() == status->ent->gid) { applies = true; break; }
                }
                if (!applies) {
                    for (const auto &p: rule.value("profiles").toArray()) {
                        if (p.toInt() == status->ent->id) { applies = true; break; }
                    }
                }
                if (!applies) continue;
                for (const auto &s: rule.value("sites").toArray()) {
                    const auto site = s.toString().trimmed();
                    if (site.isEmpty()) continue;
                    status->domainListDNSDirect += site;
                    status->domainListDirect += site;
                }
            }
        }

        // sing-box common rule object
        // sing-box removed geoip/geosite database matching in 1.12: a rule carrying either made the router
        // refuse the whole config. geoip:private has a native equivalent; other geo entries are left out
        // and named once in the log (a rule-set would be needed for them).
        auto make_rule = [&](const QStringList &list, bool isIP = false) {
            QJsonObject rule;
            //
            QJsonArray ip_cidr;
            bool ipIsPrivate = false;
            //
            QJsonArray domain_keyword;
            QJsonArray domain_subdomain;
            QJsonArray domain_regexp;
            QJsonArray domain_full;
            QStringList ignoredGeo;
            for (auto item: list) {
                if (isIP) {
                    if (item.startsWith("geoip:")) {
                        if (item.compare("geoip:private", Qt::CaseInsensitive) == 0) ipIsPrivate = true;
                        else ignoredGeo += item;
                    } else {
                        ip_cidr += item;
                    }
                } else {
                    // https://www.v2fly.org/config/dns.html#dnsobject
                    if (item.startsWith("geosite:")) {
                        ignoredGeo += item;
                    } else if (item.startsWith("full:")) {
                        domain_full += item.replace("full:", "").toLower();
                    } else if (item.startsWith("domain:")) {
                        domain_subdomain += item.replace("domain:", "").toLower();
                    } else if (item.startsWith("regexp:")) {
                        domain_regexp += LowerRegexpLiterals(item.mid(QStringLiteral("regexp:").size()));
                    } else if (item.startsWith("keyword:")) {
                        domain_keyword += item.replace("keyword:", "").toLower();
                    } else {
                        domain_subdomain += item.toLower();
                    }
                }
            }
            if (!ignoredGeo.isEmpty()) {
                static QSet<QString> reported; // once per entry and run, not on every start
                QStringList fresh;
                for (const auto &g: ignoredGeo)
                    if (!reported.contains(g)) fresh += g;
                if (!fresh.isEmpty()) {
                    for (const auto &g: fresh) reported.insert(g);
                    ProxorGui_log::Write(ProxorGui_log::Level::Warning,
                                         QStringLiteral("Routing: %1 ignored; geosite/geoip lists are not supported by this core. Use domain:, full:, keyword:, regexp: or IP ranges instead.")
                                             .arg(fresh.join(", ")));
                }
            }
            if (isIP) {
                if (ip_cidr.isEmpty() && !ipIsPrivate) return rule;
                if (!ip_cidr.isEmpty()) rule["ip_cidr"] = ip_cidr;
                if (ipIsPrivate) rule["ip_is_private"] = true;
            } else {
                if (domain_keyword.isEmpty() && domain_subdomain.isEmpty() && domain_regexp.isEmpty() && domain_full.isEmpty()) {
                    return rule;
                }
                rule["domain"] = domain_full;
                rule["domain_suffix"] = domain_subdomain; // v2ray Subdomain => sing-box suffix
                rule["domain_keyword"] = domain_keyword;
                rule["domain_regex"] = domain_regexp;
            }
            return rule;
        };

        // final add DNS
        QJsonObject dns;
        QJsonArray dnsServers;
        QJsonArray dnsRules;

        // Remote
        if (!status->forTest)
            dnsServers += BuildTypedDnsServer("dns-remote", dataStore->routing->remote_dns, tagProxy, dataStore->routing->remote_dns_strategy);

        // Direct
        const auto directDnsAddress = UseInternalTun() && dataStore->spmode_vpn && !status->forTest
                                          ? QStringLiteral("local")
                                          : dataStore->routing->direct_dns;
        // An empty direct outbound is the default dialer. sing-box rejects wrapping it
        // in a DNS detour, so direct DNS must omit detour entirely.
        QJsonObject directObj = BuildTypedDnsServer("dns-direct", directDnsAddress, {}, dataStore->routing->direct_dns_strategy);
        if (dataStore->routing->dns_final_out == "bypass") {
            dnsServers.prepend(directObj);
        } else {
            dnsServers.append(directObj);
        }
        // Proxy server names are resolved through route.default_domain_resolver (dns-direct); the legacy
        // {"outbound": "any"} DNS rule that did this is deprecated in sing-box 1.12 and removed in 1.14.

        // Fakedns
        if (dataStore->fake_dns && UseInternalTun() && dataStore->spmode_vpn && !status->forTest) {
            dnsServers += BuildTypedDnsServer("dns-fake", "fakeip");
        }

        // Underlying 100% Working DNS ?
        dnsServers += BuildTypedDnsServer("dns-local", BOX_UNDERLYING_DNS);

        // Hosts mapping (user-defined hostname -> IP overrides)
        // Format per line: "host ip [skip_ssids_csv]". If current WiFi SSID matches any in
        // the skip list, the entry is omitted (so DNS resolves naturally via dns-direct).
        const QString currentSsid = WifiMonitor::cachedSsid();
        QJsonObject hostsPredefined;
        QStringList hostsMappingDomains;
        for (const auto &line: SplitLinesSkipSharp(dataStore->routing->hosts_mapping)) {
            const auto parts = line.simplified().split(' ', Qt::SkipEmptyParts);
            if (parts.size() < 2) continue;
            const auto host = parts[0].trimmed();
            const auto ip = parts[1].trimmed();
            if (host.isEmpty() || ip.isEmpty() || !IsIpAddress(ip)) continue;
            // Skip if current SSID is in this entry's skip list.
            if (parts.size() >= 3 && !currentSsid.isEmpty()) {
                bool skip = false;
                for (const auto &ssid: parts[2].split(',', Qt::SkipEmptyParts)) {
                    if (ssid.trimmed() == currentSsid) { skip = true; break; }
                }
                if (skip) continue;
            }
            hostsPredefined[host] = QJsonArray{ip};
            hostsMappingDomains += "full:" + host;
        }
        if (!hostsPredefined.isEmpty()) {
            dnsServers += QJsonObject{
                {"tag", "dns-hosts"},
                {"type", "hosts"},
                {"predefined", hostsPredefined},
            };
        }

        // sing-box dns rule object
        auto add_rule_dns = [&](const QStringList &list, const QString &server) {
            auto rule = make_rule(list, false);
            if (rule.isEmpty()) return;
            rule["server"] = server;
            dnsRules += rule;
        };
        // Hosts rule: must come first so user-defined mappings take priority
        if (!hostsMappingDomains.isEmpty()) {
            auto hostsRule = make_rule(hostsMappingDomains, false);
            if (!hostsRule.isEmpty()) {
                hostsRule["server"] = "dns-hosts";
                dnsRules.prepend(hostsRule);
            }
        }
        add_rule_dns(status->domainListDNSRemote, "dns-remote");
        add_rule_dns(status->domainListDNSDirect, "dns-direct");

        // built-in rules
        // Answered locally with an empty NOERROR, as the legacy "rcode://success" server did (deprecated in
        // sing-box 1.12, removed in 1.14).
        if (!status->forTest) {
            dnsRules += QJsonObject{
                {"query_type", QJsonArray{32, 33}},
                {"action", "predefined"},
                {"rcode", "NOERROR"},
            };
            dnsRules += QJsonObject{
                {"domain_suffix", ".lan"},
                {"action", "predefined"},
                {"rcode", "NOERROR"},
            };
        }

        // fakedns rule
        if (dataStore->fake_dns && UseInternalTun() && dataStore->spmode_vpn && !status->forTest) {
            dnsRules += QJsonObject{
                {"inbound", "tun-in"},
                // FakeIP can only synthesize address records; preserve PTR and other DNS types.
                {"query_type", QJsonArray{1, 28}},
                {"server", "dns-fake"},
            };
        }

        // Per-server strategies (Remote/Direct DNS "strategy") live on the rules that pick the server, and
        // the first server, which answers every query no rule matched, gives the global default.
        const QMap<QString, QString> serverStrategy{
            {"dns-remote", dataStore->routing->remote_dns_strategy.trimmed()},
            {"dns-direct", dataStore->routing->direct_dns_strategy.trimmed()},
        };
        for (auto &&value: dnsRules) {
            auto rule = value.toObject();
            const auto strategy = serverStrategy.value(rule.value("server").toString());
            if (strategy.isEmpty()) continue;
            rule["strategy"] = strategy;
            value = rule;
        }
        if (!dnsServers.isEmpty()) {
            const auto finalStrategy = serverStrategy.value(dnsServers.first().toObject().value("tag").toString());
            if (!finalStrategy.isEmpty()) dns["strategy"] = finalStrategy;
        }

        dns["servers"] = dnsServers;
        dns["rules"] = dnsRules;
        dns["independent_cache"] = true;

        if (dataStore->routing->use_dns_object) {
            dns = QString2QJsonObject(dataStore->routing->dns_object);
        }
        status->result->coreConfig.insert("dns", dns);

        // Routing

        // Reject QUIC (UDP 443) BEFORE sniff: port-based rules need no protocol identification.
        // Placing this first avoids the 300ms sniff timeout on fragmented QUIC client hellos.
        // VLESS+Reality+Vision only supports TCP; UDP through VLESS causes "flow mismatch" on server.
        if (!status->forTest) {
            status->routingRules += QJsonObject{
                {"network", "udp"},
                {"port", 443},
                {"action", "reject"},
            };
        }

        if (!status->forTest && dataStore->routing->sniffing_mode != SniffingMode::DISABLE) {
            // The sniff rule action has no override_destination field (it was a legacy inbound option that
            // this sing-box no longer applies); writing it made the whole config fail to decode. "For
            // destination" therefore sniffs like "for routing".
            status->routingRules += QJsonObject{{"action", "sniff"}};
        }

        // dns hijack
        if (!status->forTest) {
            status->routingRules += QJsonObject{
                {"protocol", "dns"},
                {"action", "hijack-dns"},
            };
        }

        // sing-box routing rule object
        auto add_rule_route = [&](const QStringList &list, bool isIP, const QString &out, const QString &action = {}) {
            auto rule = make_rule(list, isIP);
            if (rule.isEmpty()) return;
            if (!action.isEmpty()) {
                rule["action"] = action;
            } else {
                rule["outbound"] = out;
            }
            status->routingRules += rule;
        };

        // final add user rule
        add_rule_route(status->domainListBlock, false, {}, "reject");
        add_rule_route(status->domainListRemote, false, tagProxy);
        add_rule_route(status->domainListDirect, false, "bypass");
        add_rule_route(status->ipListBlock, true, {}, "reject");
        add_rule_route(status->ipListRemote, true, tagProxy);
        add_rule_route(status->ipListDirect, true, "bypass");

        // built-in rules
        status->routingRules += QJsonObject{
            {"network", "udp"},
            {"port", QJsonArray{135, 137, 138, 139, 5353}},
            {"action", "reject"},
        };
        status->routingRules += QJsonObject{
            {"ip_cidr", QJsonArray{"224.0.0.0/3", "ff00::/8"}},
            {"action", "reject"},
        };
        status->routingRules += QJsonObject{
            {"source_ip_cidr", QJsonArray{"224.0.0.0/3", "ff00::/8"}},
            {"action", "reject"},
        };
        // reject traffic destined for the TUN's own subnet — any software sending to TUN-local
        // addresses must not reach the proxy outbound (would crash it); covers all configured
        // TUN addresses including IPv6, regardless of process or port
        status->routingRules += QJsonObject{
            {"ip_cidr", BuildTunAddressArray(tunIpv6())},
            {"action", "reject"},
        };

        // tun user rule
        if (UseInternalTun() && dataStore->spmode_vpn && !status->forTest) {
            auto match_out = dataStore->vpn_rule_white ? "proxy" : "bypass";

            // A list of comments only leaves nothing to match, and sing-box applies a rule with an empty list to
            // all traffic.
            if (const auto arr = SplitLinesSkipSharp(dataStore->vpn_rule_process); !arr.isEmpty()) {
                QJsonObject rule{{"outbound", match_out},
                                 {"process_name", QList2QJsonArray(arr)}};
                status->routingRules += rule;
            }

            if (const auto arr = SplitLinesSkipSharp(dataStore->vpn_rule_cidr); !arr.isEmpty()) {
                QJsonObject rule{{"outbound", match_out},
                                 {"ip_cidr", QList2QJsonArray(arr)}};
                status->routingRules += rule;
            }

            const auto autoBypass = ProxorPlatform::BuildAutoBypassProcesses(externalCorePrograms(status->result), ProxorPlatform::CompiledHostOs(), dataStore->vpn_bypass_vpn_clients);
            if (!autoBypass.processPaths.isEmpty()) {
                status->routingRules += QJsonObject{{"outbound", "bypass"}, {"process_path", QList2QJsonArray(autoBypass.processPaths)}};
            }
            if (!autoBypass.processNames.isEmpty()) {
                status->routingRules += QJsonObject{{"outbound", "bypass"}, {"process_name", QList2QJsonArray(autoBypass.processNames)}};
            }
        }

        // No geoip.db/geosite.db here: sing-box 1.12 ignores route.geoip/route.geosite, and requiring the
        // files only stopped every profile from starting where they were missing.

        // final add routing rule
        auto routingRules = QString2QJsonObject(dataStore->routing->custom)["rules"].toArray();
        if (status->forTest) routingRules = {};
        if (!status->forTest) QJSONARRAY_ADD(routingRules, QString2QJsonObject(dataStore->custom_route_global)["rules"].toArray())
        QJSONARRAY_ADD(routingRules, status->routingRules)
        auto routeObj = QJsonObject{
            {"rules", routingRules},
            {"auto_detect_interface", dataStore->spmode_vpn}, // TODO force enable?
        };
        if (!status->forTest) {
            // Whitelist mode: only the listed processes/CIDRs go through the proxy, everything else is direct
            const bool whitelistTun = UseInternalTun() && dataStore->spmode_vpn && dataStore->vpn_rule_white;
            routeObj["final"] = whitelistTun ? QString("bypass") : dataStore->routing->def_outbound;
        }
        {
            QJsonObject domainResolver{{"server", "dns-direct"}};
            if (!dataStore->routing->domain_strategy.isEmpty())
                domainResolver["strategy"] = dataStore->routing->domain_strategy;
            routeObj["default_domain_resolver"] = domainResolver;
        }
        if (status->forExport) {
            routeObj.remove("auto_detect_interface");
        }
        if (!status->forTest) {
            routeObj["find_process"] = true;
        }
        status->result->coreConfig.insert("route", routeObj);

        // experimental
        QJsonObject experimentalObj;

        if (!status->forTest) {
            QJsonObject clash_api = {
                {"default_mode", ""},
            };
            if (dataStore->core_box_clash_api > 0) {
                clash_api = {
                    {"external_controller", "127.0.0.1:" + Int2String(dataStore->core_box_clash_api)},
                    {"secret", dataStore->core_box_clash_api_secret},
                    {"external_ui", "dashboard"},
                };
            }
            experimentalObj["clash_api"] = clash_api;
        }

        if (!experimentalObj.isEmpty()) status->result->coreConfig.insert("experimental", experimentalObj);
    }

    QString WriteVPNSingBoxConfig() {
        // tun user rule
        auto match_out = dataStore->vpn_rule_white ? "proxor-socks" : "direct";
        auto no_match_out = dataStore->vpn_rule_white ? "direct" : "proxor-socks";

        // Empty lists are left out: sing-box applies a rule with an empty list to all traffic.
        QString process_name_rule;
        if (const auto arr = SplitLinesSkipSharp(dataStore->vpn_rule_process); !arr.isEmpty()) {
            QJsonObject rule{{"outbound", match_out},
                             {"process_name", QList2QJsonArray(arr)}};
            process_name_rule = "," + QJsonObject2QString(rule, false);
        }

        QString cidr_rule;
        if (const auto arr = SplitLinesSkipSharp(dataStore->vpn_rule_cidr); !arr.isEmpty()) {
            QJsonObject rule{{"outbound", match_out},
                             {"ip_cidr", QList2QJsonArray(arr)}};
            cidr_rule = "," + QJsonObject2QString(rule, false);
        }

        const auto vpnClients = ProxorPlatform::KnownVpnClientProcessNames(ProxorPlatform::CompiledHostOs());
        if (!vpnClients.isEmpty()) {
            QJsonObject rule{{"outbound", "direct"}, {"process_name", QList2QJsonArray(vpnClients)}};
            process_name_rule += "," + QJsonObject2QString(rule, false);
        }
        // External cores are not excluded here: this Tun process outlives profile switches, so it cannot know
        // the current profile's external cores. Single-core Tun excludes them (see the internal Tun rules).

        // auth
        QString socks_user_pass;
        if (dataStore->inbound_auth->NeedAuth()) {
            // Serialized, not pasted: a quote or backslash in either value would otherwise break the JSON
            // (or add fields to the outbound).
            const QJsonObject auth{{"username", dataStore->inbound_auth->username},
                                   {"password", dataStore->inbound_auth->password}};
            socks_user_pass = QJsonObject2QString(auth, true);
            socks_user_pass = socks_user_pass.mid(1, socks_user_pass.size() - 2) + ",";
        }

        const auto tunAddresses = QJsonArray2QStringCompact(BuildTunAddressArray(TunIncludesIpv6()));
        const auto dnsRemote = QJsonObject2QString(BuildTypedDnsServer("dns-remote", dataStore->routing->remote_dns, "proxor-socks", dataStore->routing->remote_dns_strategy), true);
        const auto dnsDirect = QJsonObject2QString(BuildTypedDnsServer("dns-direct", "local", {}, dataStore->routing->direct_dns_strategy), true);
        const auto dnsLocal = QJsonObject2QString(BuildTypedDnsServer("dns-local", BOX_UNDERLYING_DNS), true);
        auto routeExclusions = BuildTunRouteExclusions();
#ifdef Q_OS_WIN
        // Windows NCSI probe destinations, as for the internal Tun: only Windows needs them outside the tunnel.
        routeExclusions += "13.107.4.52/32";
        routeExclusions += "23.103.160.10/32";
        routeExclusions += "131.107.255.255/32";
#endif
        // gen config
        auto configFn = ":/proxor/vpn/sing-box-vpn.json";
        if (QFile::exists("vpn/sing-box-vpn.json")) configFn = "vpn/sing-box-vpn.json";
        auto config = ReadFileText(configFn)
                           .replace("%TUN_ADDRESSES%", tunAddresses)
                           .replace("%ROUTE_EXCLUDE_ADDRESSES%", QJsonArray2QStringCompact(routeExclusions))
                          .replace("%DNS_REMOTE_SERVER%", dnsRemote)
                          .replace("%DNS_DIRECT_SERVER%", dnsDirect)
                          .replace("%DNS_LOCAL_SERVER%", dnsLocal)
                          .replace("//%SOCKS_USER_PASS%", socks_user_pass)
                          .replace("//%PROCESS_NAME_RULE%", process_name_rule)
                          .replace("//%CIDR_RULE%", cidr_rule)
                          .replace("%MTU%", Int2String(dataStore->vpn_mtu))
                          .replace("%STACK%", Preset::SingBox::VpnImplementation.value(dataStore->vpn_implementation))
                          .replace("%TUN_NAME%", genTunName())
                          .replace("%STRICT_ROUTE%", dataStore->vpn_strict_route ? "true" : "false")
                          .replace("%FINAL_OUT%", no_match_out)
                          .replace("%FAKE_DNS_INBOUND%", dataStore->fake_dns ? "tun-in" : "empty")
                          .replace("%PORT%", Int2String(dataStore->inbound_socks_port));
        // DNS strategies: sing-box takes them on dns and on DNS rules, not on typed servers, so they are applied
        // here (the template routes everything but the core's own lookups to the first server, dns-remote).
        const auto &remoteStrategy = dataStore->routing->remote_dns_strategy;
        const auto &directStrategy = dataStore->routing->direct_dns_strategy;
        if (!remoteStrategy.isEmpty() || !directStrategy.isEmpty()) {
            QJsonParseError parseError{};
            auto doc = QJsonDocument::fromJson(config.toUtf8(), &parseError);
            if (parseError.error == QJsonParseError::NoError && doc.isObject()) {
                auto root = doc.object();
                auto dns = root["dns"].toObject();
                if (!remoteStrategy.isEmpty()) dns["strategy"] = remoteStrategy;
                if (!directStrategy.isEmpty()) {
                    auto rules = dns["rules"].toArray();
                    for (auto &&value: rules) {
                        auto rule = value.toObject();
                        if (rule["server"].toString() != "dns-direct") continue;
                        rule["strategy"] = directStrategy;
                        value = rule;
                    }
                    dns["rules"] = rules;
                }
                root["dns"] = dns;
                config = QJsonObject2QString(root, false);
            }
        }
        // write config
        QFile file;
        file.setFileName(QFileInfo(configFn).fileName());
        file.open(QIODevice::ReadWrite | QIODevice::Truncate);
        file.write(config.toUtf8());
        file.close();
        return QFileInfo(file).absoluteFilePath();
    }

    QString WriteVPNLinuxScript() {
#ifdef Q_OS_WIN
        return {};
#endif
        // The script receives the core and config as process arguments. Do not interpolate
        // user-controlled paths into a shell script that will be executed by pkexec.
        auto scriptFn = ":/proxor/vpn/vpn-run-root.sh";
        if (QFile::exists("vpn/vpn-run-root.sh")) scriptFn = "vpn/vpn-run-root.sh";
        const auto script = ReadFileText(scriptFn);
        // write script
        QFile file2;
        file2.setFileName(QFileInfo(scriptFn).fileName());
        file2.open(QIODevice::ReadWrite | QIODevice::Truncate);
        file2.write(script.toUtf8());
        file2.close();
        return QFileInfo(file2).absoluteFilePath();
    }

} // namespace ProxorGui
