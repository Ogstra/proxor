#pragma once

#include <QByteArray>
#include <QString>

namespace ProxorGui_sub {
    // Subscription bodies are often base64 that a strict single-line decode rejects: MIME-style output wrapped
    // every 76 characters, or the URL-safe alphabet (- and _) without padding. Returns the decoded bytes, or
    // nothing when the text is not base64 at all (a plain link list, Clash YAML, JSON).
    inline QByteArray DecodeSubscriptionBase64(const QString &input) {
        if (input.contains(QStringLiteral("://"))) return {};
        QByteArray compact = input.toUtf8();
        compact.removeIf([](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; });
        if (compact.isEmpty()) return {};
        for (const auto alphabet: {QByteArray::Base64Encoding, QByteArray::Base64UrlEncoding}) {
            auto r = QByteArray::fromBase64Encoding(compact, alphabet | QByteArray::AbortOnBase64DecodingErrors);
            if (r && !r.decoded.isEmpty()) return r.decoded;
        }
        return {};
    }
} // namespace ProxorGui_sub
