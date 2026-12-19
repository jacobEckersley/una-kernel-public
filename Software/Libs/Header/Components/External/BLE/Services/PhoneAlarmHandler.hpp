/**
 ******************************************************************************
 * @file    PhoneAlarmHandler.hpp
 * @brief   Phone alarm detection and ringing state machine.
 ******************************************************************************
 *
 * A phone alarm reaches the watch as an ordinary phone notification --
 * there is no alarm category in either notification protocol -- so today
 * it gets at most the one-shot notification buzz, and on some phones not
 * even that (it arrives flagged silent). This handler gives it the full
 * alarm treatment instead: persistent ringing with Stop/Snooze on the
 * watch until the user acts, the phone dismisses it, or a safety cap
 * expires.
 *
 * The handler is deliberately separate from the incoming-call alerting:
 * calls keep their own code path untouched, alarms get their own state
 * machine, and only the low-level primitives (vibration, buzzer, the
 * NotificationService action send-back) are shared.
 *
 * This class owns the policy: what counts as a phone alarm, the ring
 * cadence period, and the ringing cap. The GUI applies the cadence in
 * its per-frame tick (the same way the incoming-call screen replays its
 * alert) and reads the alarm flag this handler stamps onto the
 * notification.
 ******************************************************************************
 */

#ifndef __COMPONENT_BLE_SERVICE_PHONE_ALARM_HANDLER_HPP
#define __COMPONENT_BLE_SERVICE_PHONE_ALARM_HANDLER_HPP

#include <cstdint>
#include <memory>
#include <string>

#include "PhoneNotification.hpp"

namespace Ble
{

/**
 * @brief   Detects phone alarms among phone notifications and tracks the
 *          ringing state of the one currently going off.
 */
class PhoneAlarmHandler {
public:

    /// How often the alert (vibration + beep) replays while ringing.
    static constexpr uint32_t skRingPeriodMs = 2 * 1000;

    /// Hard bound on ringing: a missed alarm must not buzz the battery
    /// flat. The notification itself stays in the list past the cap;
    /// only the ringing stops.
    static constexpr uint32_t skMaxRingMs = 10 * 60 * 1000;

    /**
     * @brief   Whether a notification is a phone alarm going off.
     *
     * Two signals, either is enough (see isPhoneAlarm() in the source):
     * the sending app is a known clock app, or the notification's own
     * action labels are alarm-shaped (a snooze action next to a
     * dismiss/stop one). Call categories are never alarms.
     */
    static bool isPhoneAlarm(const PhoneNotification &notification);

    /**
     * @brief   Whether the notification's positive action is the snooze
     *          one. Decided from the action labels; when neither label
     *          mentions snoozing, the positive action is taken to be the
     *          dismiss one (the usual Android arrangement).
     */
    static bool positiveActionIsSnooze(const PhoneNotification &notification);

    /**
     * @brief   Offer a newly received notification to the handler.
     * @param   notification: the notification, already fully fetched.
     * @param   nowMs: current system time in milliseconds.
     * @return  'true' when the notification is a phone alarm: it is
     *          stamped as one (see PhoneNotification::markAsPhoneAlarm)
     *          and ringing (re)starts for it. A second alarm replaces
     *          one already ringing.
     */
    bool onNotificationAdded(const std::shared_ptr<PhoneNotification> &notification,
            uint32_t nowMs);

    /**
     * @brief   Stop ringing because the notification went away on the
     *          phone side (remove event) or its action was sent from the
     *          watch (Stop/Snooze pressed).
     * @param   uid: the notification the stop is about; ignored when it
     *          is not the one ringing.
     */
    void stopRinging(uint32_t uid);

    /// Stop ringing whatever is ringing (e.g. the phone link dropped).
    void stopRinging();

    bool isRinging() const { return mRinging; }
    bool isRinging(uint32_t uid) const { return mRinging && mRingingUid == uid; }
    uint32_t ringingUid() const { return mRingingUid; }

    /// Milliseconds since the current alarm started ringing.
    uint32_t ringElapsedMs(uint32_t nowMs) const;

    /// Whether the safety cap has been reached for the current alarm.
    bool ringExpired(uint32_t nowMs) const;

private:

    bool mRinging = false;
    uint32_t mRingingUid = 0;
    uint32_t mRingStartMs = 0;

    static bool isKnownClockApp(const std::string &appId);
    static bool isUpcomingAlarmReminder(const PhoneNotification &notification);
    static bool hasAlarmActionLabels(const PhoneNotification &notification);
    static bool isSnoozeLabel(const std::string &label);
    static bool isDismissLabel(const std::string &label);
    static bool labelContains(const std::string &label, const char *word);
};

}  /* namespace Ble */

#endif /* __COMPONENT_BLE_SERVICE_PHONE_ALARM_HANDLER_HPP */
