#include <gui/phonenotificationdetails_screen/PhoneNotificationDetailsView.hpp>
#include <gui/phonenotificationdetails_screen/PhoneNotificationDetailsPresenter.hpp>

#include "NotificationVibro.hpp"

PhoneNotificationDetailsPresenter::PhoneNotificationDetailsPresenter(PhoneNotificationDetailsView& v)
    : view(v)
{

}

void PhoneNotificationDetailsPresenter::activate()
{
    // Reset idle timer
    model->resetIdleTimer();

    uint32_t uid = model->getPosNotificationListUid();
    if (uid == 0) {
        uid = model->phoneNotificationGetUidForDetails();
    }

    if (uid != 0) {
        std::shared_ptr<PhoneNotification> notification = model->phoneNotificationGetByUID(uid);
        view.setNotification(notification);
    }
}

void PhoneNotificationDetailsPresenter::deactivate()
{
    model->phoneNotificationSetUidForDetails(0);
}

void PhoneNotificationDetailsPresenter::negAction(const std::shared_ptr<PhoneNotification> &notification)
{
    model->phoneNotificationNegativeAction(notification);
}

WatchSettingsLocal::AppVibro::Style PhoneNotificationDetailsPresenter::buzzStyle(
        const std::shared_ptr<PhoneNotification> &notification)
{
    if (notification == nullptr || notification->getAppId().empty()) {
        return WatchSettingsLocal::AppVibro::VIBRO_LONG;
    }

    // isAlarm is deliberately false: this reads (and below, edits) the
    // app's stored style. The ring-time resolver still forces VIBRO_LONG
    // for a firing alarm, so styling the clock app here can never weaken
    // one.
    return Settings::NotificationVibro::styleFor(model->getLocalSettings(),
            notification->getAppId(), false);
}

WatchSettingsLocal::AppVibro::Style PhoneNotificationDetailsPresenter::cycleBuzzStyle(
        const std::shared_ptr<PhoneNotification> &notification)
{
    const WatchSettingsLocal::AppVibro::Style current = buzzStyle(notification);
    if (notification == nullptr || notification->getAppId().empty()) {
        return current;
    }

    const WatchSettingsLocal::AppVibro::Style style =
            static_cast<WatchSettingsLocal::AppVibro::Style>(
                    (current + 1) % WatchSettingsLocal::AppVibro::VIBRO_COUNT);

    WatchSettingsLocal sett = model->getLocalSettings();
    Settings::NotificationVibro::setStyle(sett, notification->getAppId(),
            style, notification->getAppName());
    model->saveLocalSettings(sett);

    return style;
}

void PhoneNotificationDetailsPresenter::exit()
{
    if (model->getPosNotificationListUid()) {
        // Enter here from notification list. so go there
        model->application().gotoPhoneNotificationListScreenNoTransition();
    } else { 
        model->switchToNextPriorityScreen();
    }
}