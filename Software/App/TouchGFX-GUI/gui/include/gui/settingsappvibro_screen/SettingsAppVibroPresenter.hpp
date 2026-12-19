#ifndef SETTINGSAPPVIBROPRESENTER_HPP
#define SETTINGSAPPVIBROPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

#include <vector>

using namespace touchgfx;

class SettingsAppVibroView;

class SettingsAppVibroPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    SettingsAppVibroPresenter(SettingsAppVibroView& v);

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

    virtual ~SettingsAppVibroPresenter() {}

    virtual void onIdleTimeout() override { model->application().gotoHomeScreenNoTransition(); }

    /**
     * @brief Advance the style of the app at @p index to the next one in
     *        the cycle (Silent -> Soft -> Short -> Double -> Long -> ...),
     *        store it, and return the new style.
     */
    WatchSettingsLocal::AppVibro::Style cycleStyle(int16_t index);

private:
    SettingsAppVibroPresenter();

    SettingsAppVibroView& view;

    /// The listed apps with their current styles, in display order.
    std::vector<WatchSettingsLocal::AppVibro> mApps;
};

#endif // SETTINGSAPPVIBROPRESENTER_HPP
