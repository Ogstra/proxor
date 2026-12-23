#pragma once

// Per-server DNS strategies for sing-box 1.14 (Qt Core only, header-only so the tests need no bean machinery).

#include <QJsonArray>
#include <QJsonObject>
#include <QMap>
#include <QString>

namespace ProxorGui {

    // The record types a strategy never wants: AAAA for ipv4_only, A for ipv6_only.
    inline QJsonArray DnsTypesRejectedBy(const QString &strategy) {
        if (strategy == QLatin1String("ipv4_only")) return {28};
        if (strategy == QLatin1String("ipv6_only")) return {1};
        return {};
    }

    // Applies the strategy of each server (by tag) to a dns object whose first server answers what no rule matched.
    //
    // sing-box takes a strategy on dns itself; the one on DNS rules is deprecated, and 1.14 rejects a config that
    // has it next to a query_type rule, which Proxor always writes. So the *_only strategies become rules that
    // answer the unwanted record type with nothing, as sing-box did itself. The prefer_* ones only order the
    // addresses of the core's own lookups, which name their server and strategy, and need no rule.
    inline void ApplyDnsStrategies(QJsonObject &dns, const QMap<QString, QString> &serverStrategy) {
        const auto strategyOf = [&](const QString &tag) { return serverStrategy.value(tag).trimmed(); };
        const auto emptyAnswer = [](QJsonObject rule, const QJsonArray &types) {
            rule.remove("server");
            rule["query_type"] = types;
            rule["action"] = "predefined";
            rule["rcode"] = "NOERROR";
            return rule;
        };

        const auto finalTag = dns["servers"].toArray().first().toObject()["tag"].toString();
        const auto finalStrategy = strategyOf(finalTag);
        const auto finalRejects = DnsTypesRejectedBy(finalStrategy);

        // dns.strategy applies to every query, so an *_only one there would overrule another server's choice.
        bool overrules = false;
        for (auto it = serverStrategy.begin(); it != serverStrategy.end(); ++it) {
            const auto other = it.value().trimmed();
            if (!finalRejects.isEmpty() && !other.isEmpty() && other != finalStrategy) overrules = true;
        }
        if (!overrules && !finalStrategy.isEmpty()) dns["strategy"] = finalStrategy;

        QJsonArray rules;
        for (const auto &value: dns["rules"].toArray()) {
            const auto rule = value.toObject();
            const auto strategy = strategyOf(rule["server"].toString());
            const auto rejects = DnsTypesRejectedBy(strategy);
            const bool alreadyGlobal = !overrules && strategy == finalStrategy;
            if (!rejects.isEmpty() && !alreadyGlobal && !rule.contains("query_type")) rules += emptyAnswer(rule, rejects);
            rules += rule;
        }
        if (overrules) rules += emptyAnswer({}, finalRejects);
        dns["rules"] = rules;
    }

} // namespace ProxorGui
