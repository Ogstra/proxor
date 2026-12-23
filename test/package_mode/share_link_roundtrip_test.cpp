// Share links and the sing-box outbound of the real profile beans.
#include <QtTest>

#include "fmt/includes.h"

using namespace ProxorGui_fmt;

// Window and privilege helpers the utility sources refer to; nothing here calls them.
#if defined(Q_OS_MACOS)
namespace ProxorMac {
    void ActivateApp() {}
} // namespace ProxorMac
#elif defined(Q_OS_WIN)
#include "sys/windows/guihelper.h"
void Windows_QWidget_SetForegroundWindow(QWidget *) {}
bool Windows_IsInAdmin() { return false; }
#elif defined(Q_OS_LINUX)
#include "sys/linux/LinuxCap.h"
QString Linux_GetCapString(const QString &) { return {}; }
#endif

namespace {
    using Bean = TrojanVLESSBean;

    Bean parsed(int type, const QString &link) {
        Bean bean(type);
        if (!bean.TryParseLink(link)) qFatal("link not parsed: %s", qPrintable(link));
        return bean;
    }

    void fillStream(V2rayStreamSettings &s) {
        s.security = "tls";
        s.sni = "sni.example";
        s.alpn = "h2,http/1.1";
        s.utlsFingerprint = "firefox";
        s.allow_insecure = true;
    }
} // namespace

class ShareLinkRoundtripTest : public QObject {
    Q_OBJECT
private slots:
    void init() {
        ProxorGui::dataStore->utlsFingerprint = "";
        ProxorGui::dataStore->old_share_link_format = false;
    }

    void plainProfilesStayPlain() {
        Bean trojan(Bean::proxy_Trojan);
        trojan.password = "p";
        trojan.serverAddress = "a.example";
        QCOMPARE(parsed(Bean::proxy_Trojan, trojan.ToShareLink()).stream->security, QString());

        VMessBean vmess, back;
        vmess.uuid = "id";
        vmess.serverAddress = "a.example";
        QVERIFY(back.TryParseLink(vmess.ToShareLink()));
        QCOMPARE(back.stream->security, QString());
    }

    void vmessKeepsItsStream_data() {
        QTest::addColumn<bool>("oldFormat");
        QTest::newRow("url") << false;
        QTest::newRow("v2rayN") << true;
    }
    void vmessKeepsItsStream() {
        QFETCH(bool, oldFormat);
        ProxorGui::dataStore->old_share_link_format = oldFormat;
        VMessBean bean, back;
        bean.uuid = "id";
        bean.serverAddress = "a.example";
        bean.name = "n";
        fillStream(*bean.stream);
        bean.stream->header_type = "http";
        bean.stream->host = "h.example";
        bean.stream->path = "/p";
        bean.stream->packet_encoding = "xudp";
        QVERIFY(back.TryParseLink(bean.ToShareLink()));
        QCOMPARE(back.ToJsonBytes(), bean.ToJsonBytes());
    }

    void vlessKeepsPacketEncoding() {
        Bean bean(Bean::proxy_VLESS);
        bean.password = "id";
        bean.serverAddress = "a.example";
        bean.stream->packet_encoding = "xudp";
        QCOMPARE(parsed(Bean::proxy_VLESS, bean.ToShareLink()).ToJsonBytes(), bean.ToJsonBytes());
    }

    void httpsKeepsTls() {
        SocksHttpBean bean(SocksHttpBean::type_HTTP), back(SocksHttpBean::type_HTTP);
        bean.serverAddress = "a.example";
        bean.username = "u";
        bean.password = "p:1";
        bean.stream->security = "tls";
        bean.stream->sni = "sni.example";
        bean.stream->allow_insecure = true;
        QVERIFY(back.TryParseLink(bean.ToShareLink()));
        QCOMPARE(back.ToJsonBytes(), bean.ToJsonBytes());
    }

    void rawIsTcp() {
        QCOMPARE(parsed(Bean::proxy_VLESS, "vless://id@a.example:443?type=raw&security=tls").stream->network, QString("tcp"));
        QCOMPARE(parsed(Bean::proxy_VLESS, "vless://id@a.example:443?type=h2").stream->network, QString("http"));
    }

    void passwordWithUnescapedColon() {
        QCOMPARE(parsed(Bean::proxy_Trojan, "trojan://a:b@a.example:443").password, QString("a:b"));
        QCOMPARE(parsed(Bean::proxy_Trojan, "trojan://a%3Ab@a.example:443").password, QString("a:b"));
    }

    void anyTls() {
        auto bean = parsed(Bean::proxy_AnyTLS, "anytls://pa%40ss@a.example/?sni=sni.example&insecure=1#name");
        QCOMPARE(bean.serverPort, 443);
        QCOMPARE(bean.password, QString("pa@ss"));
        QCOMPARE(bean.name, QString("name"));
        QVERIFY(bean.stream->allow_insecure);
        QVERIFY(bean.ToShareLink().startsWith("anytls://"));
        QCOMPARE(parsed(Bean::proxy_AnyTLS, bean.ToShareLink()).ToJsonBytes(), bean.ToJsonBytes());

        const auto built = bean.BuildCoreObjSingBox();
        QCOMPARE(built.error, QString());
        QCOMPARE(built.outbound["type"].toString(), QString("anytls"));
        QCOMPARE(built.outbound["password"].toString(), QString("pa@ss"));
        QVERIFY(built.outbound["tls"].toObject()["enabled"].toBool());
        // Fields the core does not know make it reject the whole config.
        for (const auto *key: {"flow", "uuid", "transport", "packet_encoding", "multiplex"}) QVERIFY(!built.outbound.contains(key));

        bean.stream->security = "";
        QVERIFY(!bean.BuildCoreObjSingBox().error.isEmpty());
    }

    void unsupportedTransportIsExplained() {
        auto bean = parsed(Bean::proxy_VLESS, "vless://id@a.example:443?type=xhttp&security=tls");
        QVERIFY(bean.BuildCoreObjSingBox().error.contains("xhttp"));
        bean.stream->network = "ws";
        QCOMPARE(bean.BuildCoreObjSingBox().error, QString());
    }

    void alpnSpacesAreTrimmed() {
        Bean bean(Bean::proxy_Trojan);
        bean.stream->security = "tls";
        bean.stream->alpn = "h2, http/1.1,";
        QCOMPARE(bean.BuildCoreObjSingBox().outbound["tls"].toObject()["alpn"].toArray(), (QJsonArray{"h2", "http/1.1"}));
    }

    void ruleListsSkipCommentsAndBlanks() {
        // The Tun lists: nothing left must read as empty, or the rule would apply to all traffic.
        QVERIFY(SplitLinesSkipSharp("# curl\n  \n\t# ssh\n").isEmpty());
        QCOMPARE(SplitLinesSkipSharp(" curl \r\n#x\nssh"), (QStringList{"curl", "ssh"}));
    }

    void regexpEscapesKeepTheirCase() {
        QCOMPARE(LowerRegexpLiterals("^AD\\D+\\.Example\\.com$"), QString("^ad\\D+\\.example\\.com$"));
        QCOMPARE(LowerRegexpLiterals("A\\\\B"), QString("a\\\\b"));
    }

    void socksUserWithoutPassword() {
        SocksHttpBean bean(SocksHttpBean::type_Socks5);
        bean.username = "token";
        QCOMPARE(bean.BuildCoreObjSingBox().outbound["username"].toString(), QString("token"));
    }
};

QTEST_MAIN(ShareLinkRoundtripTest)
#include "share_link_roundtrip_test.moc"
