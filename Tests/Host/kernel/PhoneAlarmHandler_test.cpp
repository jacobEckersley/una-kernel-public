// Host unit tests for Ble::PhoneAlarmHandler: the phone alarm detection
// rule and the ringing state machine.
//
// Detection is the risky part of the feature -- there is no alarm
// category in the notification protocols, so the handler keys off the
// sending app and the notification's own action labels. These tests pin
// the rule down so adjusting the known-clock list later cannot silently
// change what counts as an alarm.

#include <gtest/gtest.h>

#include <ctime>
#include <memory>

#include "Components/Shared/PhoneNotification.hpp"
#include "Services/PhoneAlarmHandler.hpp"

namespace {

std::shared_ptr<PhoneNotification> Make(const char *appId,
        const char *positiveAction, const char *negativeAction,
        uint32_t uid = 42,
        PhoneNotification::Category category =
                PhoneNotification::Category::MESSAGE,
        const char *title = "Alarm", const char *msg = "08:00")
{
    std::tm ts {};
    return std::make_shared<PhoneNotification>(1000,
            PhoneNotification::Platform::ANDROID, uid, category, ts,
            title, "", msg, appId, positiveAction, negativeAction);
}

} // namespace

TEST(PhoneAlarmHandler, DetectsKnownClockWithAlarmLabels)
{
    auto n = Make("com.google.android.deskclock", "Snooze", "Dismiss");
    EXPECT_TRUE(Ble::PhoneAlarmHandler::isPhoneAlarm(*n));
}

TEST(PhoneAlarmHandler, DetectsKnownClockWithoutLabels)
{
    // The package signal stands on its own: a clock that posts no
    // action labels still gets detected.
    auto n = Make("com.sec.android.app.clockpackage", "", "");
    EXPECT_TRUE(Ble::PhoneAlarmHandler::isPhoneAlarm(*n));
}

TEST(PhoneAlarmHandler, DetectsUnknownClockByLabelsOnly)
{
    // A clock app that is not in the package list is caught by its
    // alarm-shaped actions.
    auto n = Make("com.example.fancy.clock", "Snooze", "Dismiss");
    EXPECT_TRUE(Ble::PhoneAlarmHandler::isPhoneAlarm(*n));
}

TEST(PhoneAlarmHandler, LabelMatchingIsCaseInsensitive)
{
    auto n = Make("com.example.fancy.clock", "SNOOZE", "DISMISS");
    EXPECT_TRUE(Ble::PhoneAlarmHandler::isPhoneAlarm(*n));
}

TEST(PhoneAlarmHandler, UpcomingAlarmReminderDoesNotRing)
{
    // Samsung-style reminder: posted ahead of the alarm (Jacob's phone:
    // 15 minutes before). It may carry a lone Dismiss action, but never
    // a Snooze one -- you cannot snooze an alarm that has not fired.
    auto samsung = Make("com.sec.android.app.clockpackage", "", "Dismiss", 42,
            PhoneNotification::Category::MESSAGE, "Upcoming alarm",
            "07:00 in 15 minutes");
    EXPECT_FALSE(Ble::PhoneAlarmHandler::isPhoneAlarm(*samsung));

    // Google-style reminder: abbreviated countdown in the body.
    auto google = Make("com.google.android.deskclock", "Dismiss now", "", 42,
            PhoneNotification::Category::MESSAGE, "Alarm", "in 15 min");
    EXPECT_FALSE(Ble::PhoneAlarmHandler::isPhoneAlarm(*google));
}

TEST(PhoneAlarmHandler, ReminderTextWithRealAlarmLabelsStillRings)
{
    // The label pair outranks the text check: a firing alarm whose
    // label mentions minutes is still a firing alarm.
    auto n = Make("com.google.android.deskclock", "Snooze", "Dismiss", 42,
            PhoneNotification::Category::MESSAGE, "Alarm",
            "5 minutes of meditation");
    EXPECT_TRUE(Ble::PhoneAlarmHandler::isPhoneAlarm(*n));
}

TEST(PhoneAlarmHandler, ReminderDoesNotStartRinging)
{
    Ble::PhoneAlarmHandler handler;
    auto reminder = Make("com.sec.android.app.clockpackage", "", "Dismiss", 5,
            PhoneNotification::Category::MESSAGE, "Upcoming alarm",
            "07:00 in 15 minutes");
    EXPECT_FALSE(handler.onNotificationAdded(reminder, 1000));
    EXPECT_FALSE(handler.isRinging());
    EXPECT_FALSE(reminder->isPhoneAlarm());
}

TEST(PhoneAlarmHandler, TitlelessClockNoticeDoesNotRing)
{
    // Samsung's snoozed notice: when an alarm is snoozed on the phone,
    // the clock swaps in a notice with no title and no text at all
    // (the watch showed "No Title" and nothing else). A firing alarm
    // always carries a title, so this is never the alarm.
    auto snoozed = Make("com.sec.android.app.clockpackage", "", "", 42,
            PhoneNotification::Category::MESSAGE, "", "");
    EXPECT_FALSE(Ble::PhoneAlarmHandler::isPhoneAlarm(*snoozed));
}

TEST(PhoneAlarmHandler, TitlelessNoticeDoesNotStartRinging)
{
    Ble::PhoneAlarmHandler handler;
    auto snoozed = Make("com.sec.android.app.clockpackage", "", "", 5,
            PhoneNotification::Category::MESSAGE, "", "");
    EXPECT_FALSE(handler.onNotificationAdded(snoozed, 1000));
    EXPECT_FALSE(handler.isRinging());
    EXPECT_FALSE(snoozed->isPhoneAlarm());
}

TEST(PhoneAlarmHandler, OrdinaryMessageIsNotAnAlarm)
{
    auto n = Make("com.whatsapp", "Reply", "Mark as read");
    EXPECT_FALSE(Ble::PhoneAlarmHandler::isPhoneAlarm(*n));
}

TEST(PhoneAlarmHandler, SnoozeAloneIsNotAnAlarm)
{
    // One alarm-shaped label is not enough: an alarm offers a way to
    // make it stop as well.
    auto n = Make("com.example.app", "Snooze", "Open");
    EXPECT_FALSE(Ble::PhoneAlarmHandler::isPhoneAlarm(*n));
}

TEST(PhoneAlarmHandler, CallCategoriesAreNeverAlarms)
{
    auto n = Make("com.google.android.deskclock", "Snooze", "Dismiss", 7,
            PhoneNotification::Category::INCOMING_CALL);
    EXPECT_FALSE(Ble::PhoneAlarmHandler::isPhoneAlarm(*n));
}

TEST(PhoneAlarmHandler, PositiveActionIsSnoozeMapping)
{
    auto posSnooze = Make("com.google.android.deskclock", "Snooze", "Dismiss");
    EXPECT_TRUE(Ble::PhoneAlarmHandler::positiveActionIsSnooze(*posSnooze));

    auto negSnooze = Make("com.google.android.deskclock", "Dismiss", "Snooze");
    EXPECT_FALSE(Ble::PhoneAlarmHandler::positiveActionIsSnooze(*negSnooze));

    // No snooze label anywhere: positive defaults to dismiss.
    auto noSnooze = Make("com.google.android.deskclock", "Stop", "Later");
    EXPECT_FALSE(Ble::PhoneAlarmHandler::positiveActionIsSnooze(*noSnooze));
}

TEST(PhoneAlarmHandler, RingingStartsOnlyForAlarms)
{
    Ble::PhoneAlarmHandler handler;

    auto chat = Make("com.whatsapp", "Reply", "Mark as read", 1);
    EXPECT_FALSE(handler.onNotificationAdded(chat, 1000));
    EXPECT_FALSE(handler.isRinging());
    EXPECT_FALSE(chat->isPhoneAlarm());

    auto alarm = Make("com.google.android.deskclock", "Snooze", "Dismiss", 2);
    EXPECT_TRUE(handler.onNotificationAdded(alarm, 1000));
    EXPECT_TRUE(handler.isRinging());
    EXPECT_TRUE(handler.isRinging(2));
    EXPECT_FALSE(handler.isRinging(1));
    EXPECT_EQ(handler.ringingUid(), 2u);

    // The detection result and the snooze mapping are stamped onto the
    // notification for the GUI.
    EXPECT_TRUE(alarm->isPhoneAlarm());
    EXPECT_TRUE(alarm->alarmPositiveIsSnooze());
}

TEST(PhoneAlarmHandler, StopRingingNeedsTheRingingUid)
{
    Ble::PhoneAlarmHandler handler;
    auto alarm = Make("com.google.android.deskclock", "Snooze", "Dismiss", 2);
    ASSERT_TRUE(handler.onNotificationAdded(alarm, 1000));

    handler.stopRinging(999);
    EXPECT_TRUE(handler.isRinging());

    handler.stopRinging(2);
    EXPECT_FALSE(handler.isRinging());
}

TEST(PhoneAlarmHandler, StopRingingAll)
{
    Ble::PhoneAlarmHandler handler;
    auto alarm = Make("com.google.android.deskclock", "Snooze", "Dismiss", 2);
    ASSERT_TRUE(handler.onNotificationAdded(alarm, 1000));

    handler.stopRinging();
    EXPECT_FALSE(handler.isRinging());
}

TEST(PhoneAlarmHandler, RingingCap)
{
    Ble::PhoneAlarmHandler handler;
    auto alarm = Make("com.google.android.deskclock", "Snooze", "Dismiss", 2);
    const uint32_t start = 5000;
    ASSERT_TRUE(handler.onNotificationAdded(alarm, start));

    EXPECT_EQ(handler.ringElapsedMs(start + 1234), 1234u);
    EXPECT_FALSE(handler.ringExpired(start + Ble::PhoneAlarmHandler::skMaxRingMs - 1));
    EXPECT_TRUE(handler.ringExpired(start + Ble::PhoneAlarmHandler::skMaxRingMs));
}

TEST(PhoneAlarmHandler, SecondAlarmTakesOver)
{
    Ble::PhoneAlarmHandler handler;
    auto first = Make("com.google.android.deskclock", "Snooze", "Dismiss", 2);
    auto second = Make("com.google.android.deskclock", "Snooze", "Dismiss", 3);
    ASSERT_TRUE(handler.onNotificationAdded(first, 1000));
    ASSERT_TRUE(handler.onNotificationAdded(second, 2000));

    EXPECT_TRUE(handler.isRinging(3));
    EXPECT_FALSE(handler.isRinging(2));
    // The cap runs from the second alarm, not the first.
    EXPECT_EQ(handler.ringElapsedMs(2500), 500u);
}
