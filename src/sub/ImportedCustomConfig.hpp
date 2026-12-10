#pragma once

#include <QCoreApplication>
#include <QJsonObject>
#include <QString>
#include <QStringList>

namespace ProxorGui_sub {
    // What to do with a core configuration that an imported profile brings along. A proxor:// link or a
    // subscription can carry custom_config (merged into the whole core config: inbounds, route, dns, log,
    // experimental), custom_outbound, or a custom "internal-full" profile that replaces the config entirely.
    // Values match the order of the choice in Preferences.
    enum class ImportedCustomConfigPolicy : int {
        Remove = 0, // default
        Ask = 1,
        Keep = 2,
    };

    inline ImportedCustomConfigPolicy ImportedCustomConfigPolicyFromInt(int value) {
        switch (value) {
            case 1: return ImportedCustomConfigPolicy::Ask;
            case 2: return ImportedCustomConfigPolicy::Keep;
            default: return ImportedCustomConfigPolicy::Remove;
        }
    }

    // The profile JSON of a proxor:// link (the bean's own keys: c_cfg, c_out, and core for custom beans).
    inline bool ProfileJsonIsFullCoreConfig(const QString &type, const QJsonObject &profile) {
        return type == QLatin1String("custom") && profile.value(QLatin1String("core")).toString() == QLatin1String("internal-full");
    }

    inline bool ProfileJsonHasCustomCoreConfig(const QString &type, const QJsonObject &profile) {
        return !profile.value(QLatin1String("c_cfg")).toString().trimmed().isEmpty() ||
               !profile.value(QLatin1String("c_out")).toString().trimmed().isEmpty() ||
               ProfileJsonIsFullCoreConfig(type, profile);
    }

    // Where the choice lives in the app, for messages that point to it.
    inline QString ImportedCustomConfigSettingPath() {
        return QCoreApplication::translate("ImportedCustomConfig", "Settings > Subscriptions");
    }

    // Plurals: n == 1 keeps a source string of its own so English reads right without a translation
    // file; every other count goes through %n, which a translation gives all the plural forms of its
    // language (Russian: 2, 5 and 21 each take a different form).
    inline QString CountProfiles(int n) {
        return n == 1 ? QCoreApplication::translate("ImportedCustomConfig", "1 profile")
                      : QCoreApplication::translate("ImportedCustomConfig", "%n profiles", nullptr, n);
    }

    // The question asked before the import is saved. source is the subscription name, or empty for
    // links pasted or opened by hand.
    inline QString ImportedCustomConfigQuestion(const QString &source, int withCustomConfig, int total) {
        const auto what = source.trimmed().isEmpty()
                              ? QCoreApplication::translate("ImportedCustomConfig", "This import")
                              : QCoreApplication::translate("ImportedCustomConfig", "Subscription \"%1\"").arg(source.trimmed());
        const auto count = withCustomConfig == total
                               ? (total == 1 ? QCoreApplication::translate("ImportedCustomConfig", "its only profile")
                                             : QCoreApplication::translate("ImportedCustomConfig", "all %n of its profiles", nullptr, total))
                               : QCoreApplication::translate("ImportedCustomConfig", "%1 of its %2", "3 profiles of its 20").arg(CountProfiles(withCustomConfig)).arg(total);
        return QCoreApplication::translate("ImportedCustomConfig",
                                           "%1 has %2 with their own core configuration. It is merged into the whole "
                                           "configuration when you connect and can open local proxy ports, expose the control "
                                           "API, change routing and DNS, or write files.\n\n"
                                           "Keep it only if you trust where these profiles come from.")
            .arg(what, count);
    }

    // The log line after removing it; empty when nothing was removed.
    inline QString ImportedCustomConfigLog(int removed, int dropped) {
        QStringList parts;
        if (removed > 0)
            parts += QCoreApplication::translate("ImportedCustomConfig", "removed the custom core config of %1").arg(CountProfiles(removed));
        if (dropped > 0)
            parts += dropped == 1 ? QCoreApplication::translate("ImportedCustomConfig", "left out 1 profile that replaces the whole core config")
                                  : QCoreApplication::translate("ImportedCustomConfig", "left out %n profiles that replace the whole core config", nullptr, dropped);
        if (parts.isEmpty()) return {};
        auto line = parts.join(QCoreApplication::translate("ImportedCustomConfig", " and "));
        line[0] = line[0].toUpper();
        return QCoreApplication::translate("ImportedCustomConfig", "Import: %1 (%2).").arg(line, ImportedCustomConfigSettingPath());
    }
} // namespace ProxorGui_sub
