#pragma once

#include <QJsonObject>
#include <QString>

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

    // Removes the custom core configuration. Returns false when nothing of the profile is left to import
    // (a full core config replacement), so the caller drops it.
    inline bool StripCustomCoreConfig(const QString &type, QJsonObject &profile) {
        if (ProfileJsonIsFullCoreConfig(type, profile)) return false;
        profile.remove(QLatin1String("c_cfg"));
        profile.remove(QLatin1String("c_out"));
        return true;
    }
} // namespace ProxorGui_sub
