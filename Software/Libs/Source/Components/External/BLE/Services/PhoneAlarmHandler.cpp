/**
 ******************************************************************************
 * @file    PhoneAlarmHandler.cpp
 * @brief   Phone alarm detection and ringing state machine.
 ******************************************************************************
 *
 ******************************************************************************
 */

#define LOG_MODULE_PRX      "BLE.SRV.PhoneAlarm"
#define LOG_MODULE_LEVEL    LOG_LEVEL_INFO
#include "Logger.h"

#include "PhoneAlarmHandler.hpp"

#include <array>
#include <cctype>

namespace Ble
{

bool PhoneAlarmHandler::isPhoneAlarm(const PhoneNotification &notification)
{
    // Calls have their own alerting and are never alarms, whatever app
    // or labels they carry.
    switch (notification.getCategory()) {
        case PhoneNotification::Category::INCOMING_CALL:
        case PhoneNotification::Category::ACTIVE_CALL:
        case PhoneNotification::Category::MISSED_CALL:
            return false;
        default:
            break;
    }

    // Strong signal: the notification's own actions are alarm-shaped --
    // a snooze next to a dismiss/stop. Any clock app that exposes those
    // actions is caught here, listed below or not.
    if (hasAlarmActionLabels(notification)) {
        return true;
    }

    // Broad signal: the sender is a known clock app. A clock app posts
    // few notifications other than alarms and timers, and a false
    // positive is bounded by the ringing cap and the Stop button, so
    // this is allowed to stand on its own. (The labels above cannot be
    // required as well: they are localized by the phone, so a non-English
    // clock would fail the label check while its alarm is real.)
    if (!isKnownClockApp(notification.getAppId())) {
        return false;
    }

    // ... with two exceptions. A clock app also posts clock notices
    // that are not the alarm firing:
    //
    // - an "upcoming alarm" reminder ahead of the real thing (Jacob's
    //   phone: 15 minutes before) -- that reminder must not ring, only
    //   the firing alarm may;
    // - the notice it swaps in when an alarm is snoozed on the phone,
    //   which arrives with no title and no text at all (the watch
    //   shows "No Title" and nothing else, confirmed on Jacob's
    //   Samsung). A firing alarm always carries its label or time as
    //   a title, so a title-less clock notice is never the alarm.
    //
    // The label check above runs first, so a notification carrying
    // real Snooze+Dismiss actions rings even if it trips either
    // exception.
    if (notification.getTitle().empty()) {
        return false;
    }
    return !isUpcomingAlarmReminder(notification);
}

bool PhoneAlarmHandler::isUpcomingAlarmReminder(const PhoneNotification &notification)
{
    // The reminder gives itself away in its text: it talks ABOUT a
    // future alarm ("Upcoming alarm", "in 15 minutes", "in 15 min"),
    // where the firing alarm's text is just the alarm's own label and
    // time. Match case-insensitively across title, subtitle, and body.
    static constexpr std::array<const char *, 3> skReminderMarkers = {{
        "upcoming",
        "minutes",
        " min",
    }};

    for (const char *marker : skReminderMarkers) {
        if (labelContains(notification.getTitle(), marker) ||
                labelContains(notification.getSubTitle(), marker) ||
                labelContains(notification.getMsg(), marker)) {
            return true;
        }
    }
    return false;
}

bool PhoneAlarmHandler::positiveActionIsSnooze(const PhoneNotification &notification)
{
    if (isSnoozeLabel(notification.getPositiveAction())) {
        return true;
    }
    if (isSnoozeLabel(notification.getNegativeAction())) {
        return false;
    }
    // Neither label mentions snoozing: take the positive action to be
    // the dismiss one, the usual Android arrangement.
    return false;
}

bool PhoneAlarmHandler::onNotificationAdded(
        const std::shared_ptr<PhoneNotification> &notification, uint32_t nowMs)
{
    if (!notification || !isPhoneAlarm(*notification)) {
        return false;
    }

    // Stamp the decision onto the notification itself: the object is
    // shared with the GUI, so the flag and the snooze mapping travel
    // with it and the screen does not have to detect anything again.
    notification->markAsPhoneAlarm(positiveActionIsSnooze(*notification));

    if (mRinging && mRingingUid != notification->getUid()) {
        LOG_WARNING("Alarm #%u replaces ringing alarm #%u\n",
                notification->getUid(), mRingingUid);
    }

    mRinging = true;
    mRingingUid = notification->getUid();
    mRingStartMs = nowMs;

    LOG_INFO("Alarm #%u started ringing\n", mRingingUid);
    return true;
}

void PhoneAlarmHandler::stopRinging(uint32_t uid)
{
    if (mRinging && mRingingUid == uid) {
        LOG_INFO("Alarm #%u stopped ringing\n", mRingingUid);
        mRinging = false;
        mRingingUid = 0;
    }
}

void PhoneAlarmHandler::stopRinging()
{
    if (mRinging) {
        LOG_INFO("Alarm #%u stopped ringing\n", mRingingUid);
    }
    mRinging = false;
    mRingingUid = 0;
}

uint32_t PhoneAlarmHandler::ringElapsedMs(uint32_t nowMs) const
{
    if (!mRinging || nowMs < mRingStartMs) {
        return 0;
    }
    return nowMs - mRingStartMs;
}

bool PhoneAlarmHandler::ringExpired(uint32_t nowMs) const
{
    return mRinging && ringElapsedMs(nowMs) >= skMaxRingMs;
}

bool PhoneAlarmHandler::isKnownClockApp(const std::string &appId)
{
    // THE list of known Android clock packages. This is the one place
    // to adjust when a phone's clock app is confirmed on a real device:
    // add its package name here and detection picks it up. Jacob's own
    // Clock package still has to be confirmed on-device (Dec 2026); the
    // alarm-shaped label check in isPhoneAlarm() covers clocks that are
    // not listed yet.
    static constexpr std::array<const char *, 5> skClockApps = {{
        "com.google.android.deskclock",     // Google Clock (Pixel, Play Store)
        "com.android.deskclock",            // AOSP DeskClock (and OEM skins)
        "com.sec.android.app.clockpackage", // Samsung Clock
        "com.oneplus.deskclock",            // OnePlus Clock
        "com.asus.deskclock",               // ASUS Clock
    }};

    for (const char *pkg : skClockApps) {
        if (appId == pkg) {
            return true;
        }
    }
    return false;
}

bool PhoneAlarmHandler::hasAlarmActionLabels(const PhoneNotification &notification)
{
    const std::string &positive = notification.getPositiveAction();
    const std::string &negative = notification.getNegativeAction();

    return (isSnoozeLabel(positive) && isDismissLabel(negative)) ||
            (isSnoozeLabel(negative) && isDismissLabel(positive));
}

bool PhoneAlarmHandler::isSnoozeLabel(const std::string &label)
{
    return labelContains(label, "snooze");
}

bool PhoneAlarmHandler::isDismissLabel(const std::string &label)
{
    return labelContains(label, "dismiss") || labelContains(label, "stop") ||
            labelContains(label, "turn off");
}

bool PhoneAlarmHandler::labelContains(const std::string &label, const char *word)
{
    // Case-insensitive substring search: action labels come from the
    // phone in its own capitalization ("Snooze", "DISMISS", ...).
    const size_t wordLen = std::char_traits<char>::length(word);
    if (wordLen == 0 || label.size() < wordLen) {
        return false;
    }

    for (size_t i = 0; i + wordLen <= label.size(); i++) {
        size_t j = 0;
        while (j < wordLen &&
                std::tolower(static_cast<unsigned char>(label[i + j])) ==
                        std::tolower(static_cast<unsigned char>(word[j]))) {
            j++;
        }
        if (j == wordLen) {
            return true;
        }
    }
    return false;
}

}  /* namespace Ble */
