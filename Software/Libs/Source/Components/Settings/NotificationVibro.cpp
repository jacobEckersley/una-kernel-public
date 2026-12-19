/**
 ******************************************************************************
 * @file    NotificationVibro.cpp
 * @brief   Per-app notification vibration resolution.
 ******************************************************************************
 */

#include "NotificationVibro.hpp"

namespace Settings
{

WatchSettingsLocal::AppVibro::Style NotificationVibro::styleFor(
        const WatchSettingsLocal &settings, const std::string &appId,
        bool isAlarm)
{
    // Guardrail first: a firing alarm rings at full strength even when
    // the user set its (clock) app to silent. See the header.
    if (isAlarm) {
        return WatchSettingsLocal::AppVibro::VIBRO_LONG;
    }

    for (const WatchSettingsLocal::AppVibro &entry : settings.appVibro) {
        if (entry.appId == appId) {
            return entry.style;
        }
    }

    return WatchSettingsLocal::AppVibro::VIBRO_LONG;
}

Interface::IVibro::Effect NotificationVibro::effectFor(
        WatchSettingsLocal::AppVibro::Style style)
{
    switch (style) {
        case WatchSettingsLocal::AppVibro::VIBRO_SILENT:
            return Interface::IVibro::NO_EFFECT;
        case WatchSettingsLocal::AppVibro::VIBRO_SOFT:
            return Interface::IVibro::SOFT_BUMP_100;
        case WatchSettingsLocal::AppVibro::VIBRO_SHORT:
            return Interface::IVibro::SHARP_TICK_1_100;
        case WatchSettingsLocal::AppVibro::VIBRO_DOUBLE:
            return Interface::IVibro::DOUBLE_CLICK_100;
        case WatchSettingsLocal::AppVibro::VIBRO_LONG:
        default:
            return Interface::IVibro::ALERT_1000MS_100;
    }
}

Interface::IVibro::Effect NotificationVibro::effectFor(
        const WatchSettingsLocal &settings, const std::string &appId,
        bool isAlarm)
{
    return effectFor(styleFor(settings, appId, isAlarm));
}

void NotificationVibro::setStyle(WatchSettingsLocal &settings,
        const std::string &appId, WatchSettingsLocal::AppVibro::Style style)
{
    setStyle(settings, appId, style, "");
}

void NotificationVibro::setStyle(WatchSettingsLocal &settings,
        const std::string &appId, WatchSettingsLocal::AppVibro::Style style,
        const std::string &appName)
{
    for (WatchSettingsLocal::AppVibro &entry : settings.appVibro) {
        if (entry.appId == appId) {
            entry.style = style;
            if (!appName.empty()) {
                entry.appName = appName;
            }
            return;
        }
    }

    if (settings.appVibro.size() >= skMaxEntries) {
        return;
    }

    WatchSettingsLocal::AppVibro entry;
    entry.appId = appId;
    entry.appName = appName;
    entry.style = style;
    settings.appVibro.push_back(entry);
}

} /* namespace Settings */
