#include "db/ProxyEntity.hpp"
#include "fmt/includes.h"
#include "fmt/LinkFlags.hpp"

#include <QUrlQuery>

namespace ProxorGui_fmt {

#define DECODE_V2RAY_N_1                                                                                                        \
    QString linkN = DecodeB64IfValid(SubStrBefore(SubStrAfter(link, "://"), "#"), QByteArray::Base64Option::Base64UrlEncoding); \
    if (linkN.isEmpty()) return false;                                                                                          \
    auto hasRemarks = link.contains("#");                                                                                       \
    if (hasRemarks) linkN += "#" + SubStrAfter(link, "#");                                                                      \
    auto url = ParseUrlWithUnicodeFragment("https://" + linkN);

    bool SocksHttpBean::TryParseLink(const QString &link) {
        auto url = ParseUrlWithUnicodeFragment(link);
        if (!url.isValid()) return false;
        auto query = GetQuery(url);

        if (link.startsWith("socks4")) socks_http_type = type_Socks4;
        if (link.startsWith("http")) socks_http_type = type_HTTP;
        name = DecodePercentEncodedText(url.fragment(QUrl::FullyDecoded));
        serverAddress = url.host();
        serverPort = url.port();
        username = url.userName();
        password = url.password();
        if (serverPort == -1) {
            if (socks_http_type != type_HTTP) serverPort = 1080;
            else serverPort = link.startsWith("https") ? 443 : 80;
        }

        // v2rayN fmt
        if (password.isEmpty() && !username.isEmpty()) {
            QString n = DecodeB64IfValid(username);
            if (!n.isEmpty()) {
                username = SubStrBefore(n, ":");
                password = SubStrAfter(n, ":");
            }
        }

        stream->security = GetQueryValue(query, "security", "");
        stream->sni = GetQueryValue(query, "sni");
        if (link.startsWith("https")) stream->security = "tls";
        if (IsQueryFlagOn(query.queryItemValue("allowInsecure", QUrl::FullyDecoded))) stream->allow_insecure = true;

        return !serverAddress.isEmpty();
    }

    bool TrojanVLESSBean::TryParseLink(const QString &link) {
        auto url = ParseUrlWithUnicodeFragment(link);
        if (!url.isValid()) return false;
        auto query = GetQuery(url);

        name = DecodePercentEncodedText(url.fragment(QUrl::FullyDecoded));
        serverAddress = url.host();
        serverPort = url.port();
        password = url.userName();
        // A ":" the exporter did not escape splits the password in two.
        if (!url.password().isEmpty()) password += ":" + url.password();
        if (serverPort == -1) serverPort = 443;

        // security

        // AnyTLS has no V2Ray transport.
        stream->network = proxy_type == proxy_AnyTLS ? "tcp" : NormalizeNetwork(GetQueryValue(query, "type", "tcp"));

        if (proxy_type != proxy_VLESS) {
            stream->security = GetQueryValue(query, "security", "tls").replace("reality", "tls").replace("none", "");
        } else {
            stream->security = GetQueryValue(query, "security", "").replace("reality", "tls").replace("none", "");
        }
        auto sni1 = GetQueryValue(query, "sni");
        auto sni2 = GetQueryValue(query, "peer");
        if (!sni1.isEmpty()) stream->sni = sni1;
        if (!sni2.isEmpty()) stream->sni = sni2;
        stream->alpn = GetQueryValue(query, "alpn");
        if (IsQueryFlagOn(query.queryItemValue("allowInsecure", QUrl::FullyDecoded))) stream->allow_insecure = true;
        // The AnyTLS URI calls it "insecure".
        if (IsQueryFlagOn(query.queryItemValue("insecure", QUrl::FullyDecoded))) stream->allow_insecure = true;
        stream->reality_pbk = GetQueryValue(query, "pbk", "");
        stream->reality_sid = GetQueryValue(query, "sid", "");
        stream->reality_spx = GetQueryValue(query, "spx", "");
        stream->utlsFingerprint = GetQueryValue(query, "fp", "");
        if (stream->utlsFingerprint.isEmpty()) {
            stream->utlsFingerprint = ProxorGui::dataStore->utlsFingerprint;
        }

        // type
        if (stream->network == "ws") {
            stream->path = GetQueryValue(query, "path", "");
            stream->host = GetQueryValue(query, "host", "");
        } else if (stream->network == "http") {
            stream->path = GetQueryValue(query, "path", "");
            stream->host = GetQueryValue(query, "host", "").replace("|", ",");
        } else if (stream->network == "httpupgrade") {
            stream->path = GetQueryValue(query, "path", "");
            stream->host = GetQueryValue(query, "host", "");
        } else if (stream->network == "grpc") {
            stream->path = GetQueryValue(query, "serviceName", "");
        } else if (stream->network == "tcp") {
            if (GetQueryValue(query, "headerType") == "http") {
                stream->header_type = "http";
                stream->host = GetQueryValue(query, "host", "");
                stream->path = GetQueryValue(query, "path", "");
            }
        }

        // protocol
        if (proxy_type == proxy_VLESS) {
            flow = GetQueryValue(query, "flow", "");
            stream->packet_encoding = GetQueryValue(query, "packetEncoding", "");
        }

        return !(password.isEmpty() || serverAddress.isEmpty());
    }

    bool ShadowSocksBean::TryParseLink(const QString &link) {
        if (SubStrBefore(link, "#").contains("@")) {
            // SS
            auto url = ParseUrlWithUnicodeFragment(link);
            if (!url.isValid()) return false;

            name = DecodePercentEncodedText(url.fragment(QUrl::FullyDecoded));
            serverAddress = url.host();
            serverPort = url.port();

            if (url.password().isEmpty()) {
                // traditional format
                auto method_password = DecodeB64IfValid(url.userName(), QByteArray::Base64Option::Base64UrlEncoding);
                if (method_password.isEmpty()) return false;
                method = SubStrBefore(method_password, ":");
                password = SubStrAfter(method_password, ":");
            } else {
                // 2022 format
                method = url.userName();
                password = url.password();
            }

            auto query = GetQuery(url);
            const auto pluginValue = query.queryItemValue("plugin", QUrl::FullyDecoded);
            auto pluginName = SubStrBefore(pluginValue, ";");
            if (pluginName == "simple-obfs") pluginName = "obfs-local";
            SetPluginParts(pluginName, SubStrAfter(pluginValue, ";"));
        } else {
            // v2rayN
            DECODE_V2RAY_N_1

            if (hasRemarks) name = DecodePercentEncodedText(url.fragment(QUrl::FullyDecoded));
            serverAddress = url.host();
            serverPort = url.port();
            method = url.userName();
            password = url.password();
        }
        return !(serverAddress.isEmpty() || method.isEmpty() || password.isEmpty());
    }

    bool VMessBean::TryParseLink(const QString &link) {
        // V2RayN Format
        auto linkN = DecodeB64IfValid(SubStrAfter(link, "vmess://"));
        if (!linkN.isEmpty()) {
            auto objN = QString2QJsonObject(linkN);
            if (objN.isEmpty()) return false;
            // REQUIRED
            uuid = objN["id"].toString();
            serverAddress = objN["add"].toString();
            serverPort = objN["port"].toVariant().toInt();
            // OPTIONAL
            name = DecodePercentEncodedText(objN["ps"].toString());
            aid = objN["aid"].toVariant().toInt();
            stream->host = objN["host"].toString();
            stream->path = objN["path"].toString();
            stream->sni = objN["sni"].toString();
            stream->header_type = objN["type"].toString();
            auto net = objN["net"].toString();
            if (!net.isEmpty()) {
                stream->network = NormalizeNetwork(net);
            }
            auto scy = objN["scy"].toString();
            if (!scy.isEmpty()) security = scy;
            // TLS (XTLS?)
            stream->security = objN["tls"].toString();
            stream->packet_encoding = objN["packetEncoding"].toString();
            // v2rayN also exports these; a server that needs a given ALPN or fingerprint failed without them.
            stream->alpn = objN["alpn"].toString();
            stream->utlsFingerprint = objN["fp"].toString();
            if (stream->utlsFingerprint.isEmpty()) stream->utlsFingerprint = ProxorGui::dataStore->utlsFingerprint;
            if (IsQueryFlagOn(objN["insecure"].toVariant().toString())) stream->allow_insecure = true;
            // TODO quic & kcp
            return true;
        } else {
            // https://github.com/XTLS/Xray-core/discussions/716
            auto url = ParseUrlWithUnicodeFragment(link);
            if (!url.isValid()) return false;
            auto query = GetQuery(url);

            name = DecodePercentEncodedText(url.fragment(QUrl::FullyDecoded));
            serverAddress = url.host();
            serverPort = url.port();
            uuid = url.userName();
            if (serverPort == -1) serverPort = 443;

            aid = 0; // “此分享标准仅针对 VMess AEAD 和 VLESS。”
            security = GetQueryValue(query, "encryption", "auto");

            // security
            stream->network = NormalizeNetwork(GetQueryValue(query, "type", "tcp"));
            stream->security = GetQueryValue(query, "security", "tls").replace("reality", "tls").replace("none", "");
            auto sni1 = GetQueryValue(query, "sni");
            auto sni2 = GetQueryValue(query, "peer");
            if (!sni1.isEmpty()) stream->sni = sni1;
            if (!sni2.isEmpty()) stream->sni = sni2;
            stream->alpn = GetQueryValue(query, "alpn");
            if (IsQueryFlagOn(query.queryItemValue("allowInsecure", QUrl::FullyDecoded))) stream->allow_insecure = true;
            stream->reality_pbk = GetQueryValue(query, "pbk", "");
            stream->reality_sid = GetQueryValue(query, "sid", "");
            stream->reality_spx = GetQueryValue(query, "spx", "");
            stream->utlsFingerprint = GetQueryValue(query, "fp", "");
            if (stream->utlsFingerprint.isEmpty()) {
                stream->utlsFingerprint = ProxorGui::dataStore->utlsFingerprint;
            }
            stream->packet_encoding = GetQueryValue(query, "packetEncoding", "");

            // type
            if (stream->network == "ws") {
                stream->path = GetQueryValue(query, "path", "");
                stream->host = GetQueryValue(query, "host", "");
            } else if (stream->network == "http") {
                stream->path = GetQueryValue(query, "path", "");
                stream->host = GetQueryValue(query, "host", "").replace("|", ",");
            } else if (stream->network == "httpupgrade") {
                stream->path = GetQueryValue(query, "path", "");
                stream->host = GetQueryValue(query, "host", "");
            } else if (stream->network == "grpc") {
                stream->path = GetQueryValue(query, "serviceName", "");
            } else if (stream->network == "tcp") {
                if (GetQueryValue(query, "headerType") == "http") {
                    stream->header_type = "http";
                    stream->path = GetQueryValue(query, "path", "");
                    stream->host = GetQueryValue(query, "host", "");
                }
            }
            return !(uuid.isEmpty() || serverAddress.isEmpty());
        }

        return false;
    }

    bool NaiveBean::TryParseLink(const QString &link) {
        auto url = ParseUrlWithUnicodeFragment(link);
        if (!url.isValid()) return false;

        protocol = url.scheme().replace("naive+", "");
        if (protocol != "https" && protocol != "quic") return false;

        name = DecodePercentEncodedText(url.fragment(QUrl::FullyDecoded));
        serverAddress = url.host();
        serverPort = url.port(443);
        username = url.userName();
        password = url.password();

        return !(username.isEmpty() || password.isEmpty() || serverAddress.isEmpty());
    }

    bool QUICBean::TryParseLink(const QString &link) {
        auto url = ParseUrlWithUnicodeFragment(link);
        auto query = GetQuery(url);
        // The Hysteria2 URI makes the port optional (443); the TUIC one is read the same way.
        if (url.host().isEmpty()) return false;

        if (url.scheme() == "tuic") {
            // by daeuniverse
            // https://github.com/daeuniverse/dae/discussions/182

            name = DecodePercentEncodedText(url.fragment(QUrl::FullyDecoded));
            serverAddress = url.host();
            serverPort = url.port(443);

            uuid = url.userName();
            password = url.password();

            congestionControl = query.queryItemValue("congestion_control", QUrl::FullyDecoded);
            alpn = query.queryItemValue("alpn", QUrl::FullyDecoded);
            sni = query.queryItemValue("sni", QUrl::FullyDecoded);
            udpRelayMode = query.queryItemValue("udp_relay_mode", QUrl::FullyDecoded);
            allowInsecure = IsQueryFlagOn(query.queryItemValue("allow_insecure", QUrl::FullyDecoded));
            disableSni = query.queryItemValue("disable_sni", QUrl::FullyDecoded) == "1";
        } else if (QStringList{"hy2", "hysteria2"}.contains(url.scheme())) {
            name = DecodePercentEncodedText(url.fragment(QUrl::FullyDecoded));
            serverAddress = url.host();
            serverPort = url.port(443);
            hopPort = query.queryItemValue("mport", QUrl::FullyDecoded);
            obfsPassword = query.queryItemValue("obfs-password", QUrl::FullyDecoded);
            allowInsecure = IsQueryFlagOn(query.queryItemValue("insecure", QUrl::FullyDecoded));

            if (url.password().isEmpty()) {
                password = url.userName();
            } else {
                password = url.userName() + ":" + url.password();
            }

            sni = query.queryItemValue("sni", QUrl::FullyDecoded);
        }

        return true;
    }

} // namespace ProxorGui_fmt
