#ifndef PHONENOTIFICATIONDETAILSPRESENTER_HPP
#define PHONENOTIFICATIONDETAILSPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class PhoneNotificationDetailsView;

class PhoneNotificationDetailsPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    PhoneNotificationDetailsPresenter(PhoneNotificationDetailsView& v);

    /**
     * The activate function is called automatically when this screen is "switched in"
     * (ie. made active). Initialization logic can be placed here.
     */
    virtual void activate();

    /**
     * The deactivate function is called automatically when this screen is "switched out"
     * (ie. made inactive). Teardown functionality can be placed here.
     */
    virtual void deactivate();

    virtual ~PhoneNotificationDetailsPresenter() {}

    virtual void onIdleTimeout() override { model->application().gotoHomeScreenNoTransition(); }

    void negAction(const std::shared_ptr<PhoneNotification> &notification);

    /**
     * @brief The vibration style stored for the notification's app
     *        (VIBRO_LONG when the app has no entry of its own).
     * @note  This is the stored style, not the ring-time one: for an
     *        alarm the resolver still forces VIBRO_LONG when it rings,
     *        whatever is stored here.
     */
    WatchSettingsLocal::AppVibro::Style buzzStyle(
            const std::shared_ptr<PhoneNotification> &notification);

    /**
     * @brief Advance the style of the notification's app to the next one
     *        in the cycle (Silent -> Soft -> Short -> Double -> Long ->
     *        ...), store it along with the app's friendly name, and
     *        return the new style.
     */
    WatchSettingsLocal::AppVibro::Style cycleBuzzStyle(
            const std::shared_ptr<PhoneNotification> &notification);

    void exit();

private:
    PhoneNotificationDetailsPresenter();

    PhoneNotificationDetailsView& view;
};

#endif // PHONENOTIFICATIONDETAILSPRESENTER_HPP
