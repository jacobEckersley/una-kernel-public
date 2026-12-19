#include <gui/settingsappvibro_screen/SettingsAppVibroView.hpp>
#include <gui/settingsappvibro_screen/SettingsAppVibroPresenter.hpp>

#include "NotificationVibro.hpp"

SettingsAppVibroPresenter::SettingsAppVibroPresenter(SettingsAppVibroView& v)
    : view(v)
{

}

void SettingsAppVibroPresenter::activate()
{
    mApps.clear();

    const WatchSettingsLocal &sett = model->getLocalSettings();

    // Apps the user has already given a style come first, in stored
    // order; then every app that has a notification on the watch and no
    // style of its own yet, at the default.
    for (const WatchSettingsLocal::AppVibro &entry : sett.appVibro) {
        mApps.push_back(entry);
    }

    for (const std::shared_ptr<PhoneNotification> &notification :
            model->phoneNotificationGetAll()) {
        if (notification == nullptr || notification->getAppId().empty()) {
            continue;
        }

        const std::string &appId = notification->getAppId();
        bool known = false;
        for (const WatchSettingsLocal::AppVibro &app : mApps) {
            if (app.appId == appId) {
                known = true;
                break;
            }
        }

        if (!known) {
            WatchSettingsLocal::AppVibro entry;
            entry.appId = appId;
            entry.style = WatchSettingsLocal::AppVibro::VIBRO_LONG;
            mApps.push_back(entry);
        }
    }

    if (mApps.size() > Menu::skMaxNumberOfItems) {
        mApps.resize(Menu::skMaxNumberOfItems);
    }

    view.setApps(mApps);

    // Reset idle timer
    model->resetIdleTimer();
}

void SettingsAppVibroPresenter::deactivate()
{

}

WatchSettingsLocal::AppVibro::Style SettingsAppVibroPresenter::cycleStyle(int16_t index)
{
    if (index < 0 || index >= static_cast<int16_t>(mApps.size())) {
        return WatchSettingsLocal::AppVibro::VIBRO_LONG;
    }

    const WatchSettingsLocal::AppVibro::Style style =
            static_cast<WatchSettingsLocal::AppVibro::Style>(
                    (mApps[index].style + 1) %
                    WatchSettingsLocal::AppVibro::VIBRO_COUNT);
    mApps[index].style = style;

    WatchSettingsLocal sett = model->getLocalSettings();
    Settings::NotificationVibro::setStyle(sett, mApps[index].appId, style);
    model->saveLocalSettings(sett);

    return style;
}
