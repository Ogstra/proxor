#pragma once

#include <QString>
#include <QStringList>

namespace ProxorPlatform {
    // WinINet wildcard for an IPv4 CIDR: the octets the prefix fixes, then "*". A prefix that is not a
    // multiple of 8 is widened to the enclosing octet boundary (10.1.4.0/22 -> "10.1.*"). Empty if invalid.
    inline QString WinInetWildcardForCidr(const QString &cidr) {
        const auto parts = cidr.split(QLatin1Char('/'));
        if (parts.size() != 2) return {};
        bool ok = false;
        const int prefix = parts[1].toInt(&ok);
        const auto octets = parts[0].split(QLatin1Char('.'));
        if (!ok || prefix < 8 || prefix > 32 || octets.size() != 4) return {};
        const int fixed = prefix / 8;
        if (fixed == 4) return parts[0];
        return QStringList(octets.mid(0, fixed)).join(QLatin1Char('.')) + QStringLiteral(".*");
    }

    // WinINet ProxyOverride for System Proxy on Windows, matching macOS (MacDefaultProxyBypass with
    // ReplaceBlanketPrivateRanges): loopback, link-local, CGNAT, the private networks this machine is
    // attached to (not every RFC 1918 range, so remote private networks still reach the proxy) and names
    // without a dot. WinINet matches wildcards, not CIDR, so 100.64.0.0/10 is spelled out per second octet.
    inline QString WindowsProxyBypassList(const QStringList &attachedPrivateCidrs) {
        QStringList entries{QStringLiteral("localhost"), QStringLiteral("127.*"), QStringLiteral("169.254.*")};
        for (int octet = 64; octet <= 127; ++octet) entries += QStringLiteral("100.%1.*").arg(octet);
        for (const auto &cidr: attachedPrivateCidrs) {
            const auto wildcard = WinInetWildcardForCidr(cidr);
            if (!wildcard.isEmpty() && !entries.contains(wildcard)) entries += wildcard;
        }
        entries += QStringLiteral("<local>");
        return entries.join(QLatin1Char(';'));
    }
} // namespace ProxorPlatform
