#ifndef PHONENOTIFICATIONVIEW_HPP
#define PHONENOTIFICATIONVIEW_HPP

#include <gui_generated/phonenotification_screen/PhoneNotificationViewBase.hpp>
#include <gui/phonenotification_screen/PhoneNotificationPresenter.hpp>

class PhoneNotificationView : public PhoneNotificationViewBase
{
public:
    PhoneNotificationView();
    virtual ~PhoneNotificationView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();

    void setNotification(std::shared_ptr<PhoneNotification> notification);

    void removed(uint32_t uid, bool all);
    uint32_t getUid();
    bool isCall();

protected:
    static const uint16_t skTimeout = GUI_CONFIG_MS_2_TICKS(5 * 1000);
    uint16_t mCounter = skTimeout;
    std::shared_ptr<PhoneNotification> mNotification;

    static const uint16_t skIncominCallPeriod = GUI_CONFIG_MS_2_TICKS(2 * 1000);
    uint16_t mIncominCallCounter = skIncominCallPeriod;

    // Phone alarm ringing state. The cadence and the cap mirror the
    // policy in Ble::PhoneAlarmHandler (Libs): the alert replays every
    // ~2 s and ringing stops after 10 minutes even if nobody answers.
    // The view drives both from its tick, the same way the incoming
    // call replay above is driven.
    static const uint16_t skPhoneAlarmPeriod = GUI_CONFIG_MS_2_TICKS(2 * 1000);
    static const uint32_t skPhoneAlarmMaxTicks = GUI_CONFIG_MS_2_TICKS(10 * 60 * 1000);
    uint16_t mPhoneAlarmCounter = skPhoneAlarmPeriod;
    uint32_t mPhoneAlarmElapsedTicks = 0;
    bool mPhoneAlarmMuted = false;  // R2 silences the ringing, popup stays

    virtual void handleTickEvent() override;
    virtual void handleKeyEvent(uint8_t key) override;

    void setCategoryStyle(PhoneNotification::Category category);
    void fillActiveCallTime();
    bool isHigherPriority(PhoneNotification::Category n, PhoneNotification::Category o);

    bool isPhoneAlarm();
    void setPhoneAlarmStyle();
    void phoneAlarmDismiss();
    void phoneAlarmSnooze();

    
};

#endif // PHONENOTIFICATIONVIEW_HPP
