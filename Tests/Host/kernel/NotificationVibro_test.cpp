// Host unit tests for Settings::NotificationVibro: the per-app
// notification vibration resolution.
//
// The two rules that matter are pinned here: an app the user never
// styled buzzes exactly as every notification did before the feature
// (the one-second alert), and a phone alarm can never be weakened by a
// per-app style -- the clock app is the one a user would set to silent.

#include <gtest/gtest.h>

#include "NotificationVibro.hpp"

namespace {

using Style = WatchSettingsLocal::AppVibro::Style;
using NVibro = Settings::NotificationVibro;

WatchSettingsLocal SettingsWith(const char *appId, Style style)
{
    WatchSettingsLocal settings;
    NVibro::setStyle(settings, appId, style);
    return settings;
}

} // namespace

TEST(NotificationVibro, UnknownAppDefaultsToLong)
{
    WatchSettingsLocal settings;
    EXPECT_EQ(NVibro::styleFor(settings, "com.example.chat", false),
            Style::VIBRO_LONG);
    EXPECT_EQ(NVibro::effectFor(settings, "com.example.chat", false),
            Interface::IVibro::ALERT_1000MS_100);
}

TEST(NotificationVibro, EachStyleResolvesToItsEffect)
{
    EXPECT_EQ(NVibro::effectFor(Style::VIBRO_SILENT),
            Interface::IVibro::NO_EFFECT);
    EXPECT_EQ(NVibro::effectFor(Style::VIBRO_SOFT),
            Interface::IVibro::SOFT_BUMP_100);
    EXPECT_EQ(NVibro::effectFor(Style::VIBRO_SHORT),
            Interface::IVibro::BUZZ_1_100);
    EXPECT_EQ(NVibro::effectFor(Style::VIBRO_DOUBLE),
            Interface::IVibro::SHORT_DOUBLE_CLICK_STRONG_1_100);
    EXPECT_EQ(NVibro::effectFor(Style::VIBRO_LONG),
            Interface::IVibro::ALERT_1000MS_100);
}

TEST(NotificationVibro, StoredStyleIsUsedForThatAppOnly)
{
    WatchSettingsLocal settings =
            SettingsWith("com.example.chat", Style::VIBRO_SHORT);

    EXPECT_EQ(NVibro::effectFor(settings, "com.example.chat", false),
            Interface::IVibro::BUZZ_1_100);
    // A different app keeps the default.
    EXPECT_EQ(NVibro::effectFor(settings, "com.example.mail", false),
            Interface::IVibro::ALERT_1000MS_100);
}

TEST(NotificationVibro, SilentMeansNoEffect)
{
    WatchSettingsLocal settings =
            SettingsWith("com.example.chat", Style::VIBRO_SILENT);
    EXPECT_EQ(NVibro::effectFor(settings, "com.example.chat", false),
            Interface::IVibro::NO_EFFECT);
}

TEST(NotificationVibro, AlarmAlwaysLongEvenWhenAppIsSilent)
{
    // The guardrail: the clock app set to Silent must not mute a firing
    // alarm from that same app.
    WatchSettingsLocal settings = SettingsWith(
            "com.sec.android.app.clockpackage", Style::VIBRO_SILENT);

    EXPECT_EQ(NVibro::styleFor(settings,
                    "com.sec.android.app.clockpackage", true),
            Style::VIBRO_LONG);
    EXPECT_EQ(NVibro::effectFor(settings,
                    "com.sec.android.app.clockpackage", true),
            Interface::IVibro::ALERT_1000MS_100);

    // An alarm from an app with no entry is Long too.
    WatchSettingsLocal empty;
    EXPECT_EQ(NVibro::effectFor(empty, "com.example.clock", true),
            Interface::IVibro::ALERT_1000MS_100);
}

TEST(NotificationVibro, SetStyleReplacesEntryInsteadOfDuplicating)
{
    WatchSettingsLocal settings;
    NVibro::setStyle(settings, "com.example.chat", Style::VIBRO_SOFT);
    NVibro::setStyle(settings, "com.example.chat", Style::VIBRO_DOUBLE);

    ASSERT_EQ(settings.appVibro.size(), 1u);
    EXPECT_EQ(settings.appVibro[0].style, Style::VIBRO_DOUBLE);
}

TEST(NotificationVibro, SetStyleCapsEntriesButStillUpdatesExisting)
{
    WatchSettingsLocal settings;
    for (size_t i = 0; i < NVibro::skMaxEntries; ++i) {
        NVibro::setStyle(settings,
                "com.example.app" + std::to_string(i), Style::VIBRO_SOFT);
    }
    ASSERT_EQ(settings.appVibro.size(), NVibro::skMaxEntries);

    // A new app past the cap is not stored and keeps the default.
    NVibro::setStyle(settings, "com.example.one.too.many",
            Style::VIBRO_SILENT);
    EXPECT_EQ(settings.appVibro.size(), NVibro::skMaxEntries);
    EXPECT_EQ(NVibro::styleFor(settings, "com.example.one.too.many", false),
            Style::VIBRO_LONG);

    // An app already in the table can still be re-styled.
    NVibro::setStyle(settings, "com.example.app0", Style::VIBRO_SILENT);
    EXPECT_EQ(NVibro::styleFor(settings, "com.example.app0", false),
            Style::VIBRO_SILENT);
}

TEST(NotificationVibro, SettingsEqualityCoversAppVibro)
{
    WatchSettingsLocal a;
    WatchSettingsLocal b;
    EXPECT_EQ(a, b);

    NVibro::setStyle(b, "com.example.chat", Style::VIBRO_SHORT);
    EXPECT_NE(a, b);
}

TEST(NotificationVibro, SetStyleWithNameStoresTheFriendlyName)
{
    WatchSettingsLocal settings;
    NVibro::setStyle(settings, "com.example.chat", Style::VIBRO_SHORT,
            "Chat");

    ASSERT_EQ(settings.appVibro.size(), 1u);
    EXPECT_EQ(settings.appVibro[0].appName, "Chat");
    EXPECT_EQ(settings.appVibro[0].style, Style::VIBRO_SHORT);
}

TEST(NotificationVibro, SetStyleWithoutNameKeepsTheStoredName)
{
    // The plain setStyle (no name) must not erase a name learned earlier:
    // callers that never see notifications use it too.
    WatchSettingsLocal settings;
    NVibro::setStyle(settings, "com.example.chat", Style::VIBRO_SHORT,
            "Chat");
    NVibro::setStyle(settings, "com.example.chat", Style::VIBRO_DOUBLE);

    ASSERT_EQ(settings.appVibro.size(), 1u);
    EXPECT_EQ(settings.appVibro[0].appName, "Chat");
    EXPECT_EQ(settings.appVibro[0].style, Style::VIBRO_DOUBLE);
}

TEST(NotificationVibro, SetStyleWithNewNameUpdatesItButEmptyNameDoesNot)
{
    WatchSettingsLocal settings;
    NVibro::setStyle(settings, "com.example.chat", Style::VIBRO_SHORT,
            "Chat");
    NVibro::setStyle(settings, "com.example.chat", Style::VIBRO_SOFT,
            "Chat App");
    EXPECT_EQ(settings.appVibro[0].appName, "Chat App");

    // A fetch that carried no name must not clear the stored one.
    NVibro::setStyle(settings, "com.example.chat", Style::VIBRO_LONG, "");
    EXPECT_EQ(settings.appVibro[0].appName, "Chat App");
}
