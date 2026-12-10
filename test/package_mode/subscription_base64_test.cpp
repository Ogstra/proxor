#include <QtTest>

#include "sub/SubscriptionBase64.hpp"

using ProxorGui_sub::DecodeSubscriptionBase64;

class SubscriptionBase64Test : public QObject {
    Q_OBJECT
private slots:
    void wrappedLines() {
        const QByteArray raw = "ss://YWVzLTEyOC1nY206cGFzcw@1.2.3.4:8388#a\nvless://u@1.2.3.4:443?security=none#b\ntrojan://p@1.2.3.4:443#c\n";
        QByteArray b64 = raw.toBase64();
        QByteArray wrapped;
        for (int i = 0; i < b64.size(); i += 76) wrapped += b64.mid(i, 76) + "\r\n";
        QCOMPARE(DecodeSubscriptionBase64(QString::fromLatin1(wrapped)), raw);
    }
    void urlSafeWithoutPadding() {
        const QByteArray raw = "trojan://p@1.2.3.4:443#~~~~>>>???\n";
        QByteArray b64 = raw.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals);
        QVERIFY(b64.contains('-') || b64.contains('_'));
        QCOMPARE(DecodeSubscriptionBase64(QString::fromLatin1(b64)), raw);
    }
    void notBase64() {
        QVERIFY(DecodeSubscriptionBase64(QStringLiteral("trojan://p@1.2.3.4:443#a\nss://x@1.2.3.4:1#b")).isEmpty());
        QVERIFY(DecodeSubscriptionBase64(QStringLiteral("proxies:\n  - {name: a, type: ss}")).isEmpty());
        QVERIFY(DecodeSubscriptionBase64(QStringLiteral("{\"servers\": []}")).isEmpty());
        QVERIFY(DecodeSubscriptionBase64(QStringLiteral("  \n")).isEmpty());
    }
};

QTEST_GUILESS_MAIN(SubscriptionBase64Test)
#include "subscription_base64_test.moc"
