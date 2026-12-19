#ifndef PHONENOTIFICATIONDETAILSVIEW_HPP
#define PHONENOTIFICATIONDETAILSVIEW_HPP

#include <gui_generated/phonenotificationdetails_screen/PhoneNotificationDetailsViewBase.hpp>
#include <gui/phonenotificationdetails_screen/PhoneNotificationDetailsPresenter.hpp>

class PhoneNotificationDetailsView : public PhoneNotificationDetailsViewBase
{
public:
    PhoneNotificationDetailsView();
    virtual ~PhoneNotificationDetailsView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();

    void setNotification(std::shared_ptr<PhoneNotification> notification);

protected:
    std::shared_ptr<PhoneNotification> mNotification;
    int16_t mScrollSteps = 0;

    virtual void handleTickEvent() override;
    virtual void handleKeyEvent(uint8_t key) override;

    void setCategoryStyle(PhoneNotification::Category category);
    void updateScroll();

    /// Re-show the "Buzz: <style>" line for the given style.
    void updateBuzzLine(WatchSettingsLocal::AppVibro::Style style);

    /// The per-app buzz line ("Buzz: Long"). It lives in the view rather
    /// than the generated base -- the base has no spare text widget, and
    /// keeping it here leaves the generated files untouched.
    touchgfx::TextAreaWithOneWildcard mBuzzLine;
    static const uint16_t BUZZ_SIZE = 40;
    touchgfx::Unicode::UnicodeChar mBuzzBuffer[BUZZ_SIZE];
};

#endif // PHONENOTIFICATIONDETAILSVIEW_HPP
