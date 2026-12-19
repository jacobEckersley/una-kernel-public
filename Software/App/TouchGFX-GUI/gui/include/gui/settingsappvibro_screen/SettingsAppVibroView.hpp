#ifndef SETTINGSAPPVIBROVIEW_HPP
#define SETTINGSAPPVIBROVIEW_HPP

#include <gui_generated/settingsappvibro_screen/SettingsAppVibroViewBase.hpp>
#include <gui/settingsappvibro_screen/SettingsAppVibroPresenter.hpp>

#include <vector>

class SettingsAppVibroView : public SettingsAppVibroViewBase
{
public:
    SettingsAppVibroView();
    virtual ~SettingsAppVibroView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();

    /** @brief Fill the list: one row per app, showing its current style. */
    void setApps(const std::vector<WatchSettingsLocal::AppVibro> &apps);
    /** @brief Re-show the style of the row at @p index after it changed. */
    void setStyle(int16_t index, WatchSettingsLocal::AppVibro::Style style);

protected:
    virtual void handleKeyEvent(uint8_t key) override;

private:
    void configRow(int16_t index);
    static const char *styleName(WatchSettingsLocal::AppVibro::Style style);

    /// The listed apps with their current styles, in display order.
    std::vector<WatchSettingsLocal::AppVibro> mApps;
    /// True when no app has a style and no notification has been received:
    /// the list shows a single "no notifications" row instead.
    bool mEmpty = true;
};

#endif // SETTINGSAPPVIBROVIEW_HPP
