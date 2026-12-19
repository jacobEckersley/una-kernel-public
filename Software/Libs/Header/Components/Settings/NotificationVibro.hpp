/**
 ******************************************************************************
 * @file    NotificationVibro.hpp
 * @brief   Per-app notification vibration resolution.
 ******************************************************************************
 *
 * Every phone notification used to get the same one-second buzz, so the
 * buzz carried no information: a chat message and a delivery update felt
 * identical. The user can now give each app its own vibration style
 * (WatchSettingsLocal::AppVibro) -- silent, soft, short, double or long --
 * and this class is the single place that turns a notification into the
 * motor effect it should play.
 *
 * Two rules are pinned here rather than at the call sites:
 *
 * - An app with no stored entry gets VIBRO_LONG, the one-second alert
 *   every notification used before per-app styles existed. Nothing gets
 *   quieter because the user never visited the settings screen.
 *
 * - A phone alarm ALWAYS gets VIBRO_LONG, whatever style its app has
 *   stored. The clock app is exactly the app a user might set to silent,
 *   and a per-app style must never weaken a firing alarm. (The alarm
 *   ringing replays through the same play path as the one-shot buzz.)
 ******************************************************************************
 */

#ifndef __NOTIFICATION_VIBRO_HPP
#define __NOTIFICATION_VIBRO_HPP

#include <cstddef>
#include <string>

#include "WatchSettingsLocal.hpp"
#include "IVibro.hpp"

namespace Settings
{

/**
 * @brief   Resolves which vibration (if any) a phone notification plays.
 */
class NotificationVibro {
public:

    /// Upper bound on stored per-app entries. The settings file is JSON in
    /// a fixed-size buffer; the cap keeps a long tail of one-off apps from
    /// crowding out the room the rest of the settings need.
    static constexpr size_t skMaxEntries = 32;

    /**
     * @brief   The style that applies to a notification.
     * @param   settings: the local watch settings holding the entries.
     * @param   appId: package name of the app that sent the notification.
     * @param   isAlarm: the notification is a phone alarm going off.
     * @return  The stored style for the app, VIBRO_LONG when the app has
     *          no entry, and always VIBRO_LONG for an alarm.
     */
    static WatchSettingsLocal::AppVibro::Style styleFor(
            const WatchSettingsLocal &settings, const std::string &appId,
            bool isAlarm);

    /**
     * @brief   The motor effect a style plays.
     * @return  The effect, or NO_EFFECT for VIBRO_SILENT.
     */
    static Interface::IVibro::Effect effectFor(
            WatchSettingsLocal::AppVibro::Style style);

    /**
     * @brief   The motor effect a notification plays: styleFor + effectFor.
     * @return  The effect, or NO_EFFECT when nothing should vibrate.
     */
    static Interface::IVibro::Effect effectFor(const WatchSettingsLocal &settings,
            const std::string &appId, bool isAlarm);

    /**
     * @brief   Store the style for an app, replacing any existing entry.
     * @note    When the table is full (skMaxEntries) and the app has no
     *          entry yet, the style is not stored: the app keeps the
     *          default. An existing entry can always be changed.
     */
    static void setStyle(WatchSettingsLocal &settings, const std::string &appId,
            WatchSettingsLocal::AppVibro::Style style);

    /**
     * @brief   Store the style for an app, along with its friendly name.
     * @param   appName: the app's human-readable name, as last seen on one
     *          of its notifications. An empty name never erases a stored
     *          one: not every fetch carries a name, and losing the name
     *          would drop the settings list back to package names.
     * @note    Same storage rules as setStyle() above.
     */
    static void setStyle(WatchSettingsLocal &settings, const std::string &appId,
            WatchSettingsLocal::AppVibro::Style style,
            const std::string &appName);
};

} /* namespace Settings */

#endif /* __NOTIFICATION_VIBRO_HPP */
