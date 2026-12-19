#include <gui/settingsappvibro_screen/SettingsAppVibroView.hpp>

SettingsAppVibroView::SettingsAppVibroView()
{

}

void SettingsAppVibroView::setupScreen()
{
    SettingsAppVibroViewBase::setupScreen();

    menu.setTitle(T_TEXT_NOTIFICATIONS);
}

void SettingsAppVibroView::tearDownScreen()
{
    SettingsAppVibroViewBase::tearDownScreen();
}

void SettingsAppVibroView::setApps(const std::vector<WatchSettingsLocal::AppVibro> &apps)
{
    mApps = apps;
    if (mApps.size() > Menu::skMaxNumberOfItems) {
        mApps.resize(Menu::skMaxNumberOfItems);
    }
    mEmpty = mApps.empty();

    // With nothing to list the menu still needs one row: it carries the
    // "no notifications" text and Select on it does nothing.
    menu.setNumberOfItems(mEmpty ? 1 : static_cast<int16_t>(mApps.size()));

    if (mEmpty) {
        MenuItemSelected *pS = menu.getSelectedItem(0);
        pS->config(T_TEXT_NO_NOTIFICATIONS);
        MenuItemNotSelected *pN = menu.getNotSelectedItem(0);
        pN->config(T_TEXT_NO_NOTIFICATIONS);
    } else {
        for (int16_t i = 0; i < static_cast<int16_t>(mApps.size()); ++i) {
            configRow(i);
        }
    }

    menu.invalidate();
}

void SettingsAppVibroView::setStyle(int16_t index,
        WatchSettingsLocal::AppVibro::Style style)
{
    if (index < 0 || index >= static_cast<int16_t>(mApps.size())) {
        return;
    }

    mApps[index].style = style;
    configRow(index);
    menu.invalidate();
}

void SettingsAppVibroView::configRow(int16_t index)
{
    // The row shows the app's friendly name when the phone sent one with
    // its notifications, and the package name otherwise, with the style
    // as the tip under it. Both are plain strings, so they go through the
    // items' dynamic-text config; the buffers only have to live for the
    // call, the items copy the text into their own. The size matches the
    // menu items' text buffer (TEXT_SIZE in the item base classes).
    static constexpr uint16_t kTextSize = 32;
    const std::string &label = mApps[index].appName.empty() ?
            mApps[index].appId : mApps[index].appName;
    touchgfx::Unicode::UnicodeChar appBuffer[kTextSize];
    touchgfx::Unicode::fromUTF8(
            reinterpret_cast<const uint8_t *>(label.c_str()),
            appBuffer, kTextSize);

    touchgfx::Unicode::UnicodeChar styleBuffer[kTextSize];
    touchgfx::Unicode::fromUTF8(
            reinterpret_cast<const uint8_t *>(styleName(mApps[index].style)),
            styleBuffer, kTextSize);

    MenuItemSelected *pS = menu.getSelectedItem(index);
    pS->configTip(appBuffer, styleBuffer);

    MenuItemNotSelected *pN = menu.getNotSelectedItem(index);
    pN->configTip(appBuffer, styleBuffer);
}

const char *SettingsAppVibroView::styleName(WatchSettingsLocal::AppVibro::Style style)
{
    switch (style) {
        case WatchSettingsLocal::AppVibro::VIBRO_SILENT: return "Silent";
        case WatchSettingsLocal::AppVibro::VIBRO_SOFT:   return "Soft";
        case WatchSettingsLocal::AppVibro::VIBRO_SHORT:  return "Short";
        case WatchSettingsLocal::AppVibro::VIBRO_DOUBLE: return "Double";
        case WatchSettingsLocal::AppVibro::VIBRO_LONG:
        default:                                          return "Long";
    }
}

void SettingsAppVibroView::handleKeyEvent(uint8_t key)
{
    if (key == Gui::Config::Button::L1) {
        menu.selectPrev();
    }

    if (key == Gui::Config::Button::L2) {
        menu.selectNext();
    }

    if (key == Gui::Config::Button::R1) {
        const uint32_t id = menu.getSelectedItem();
        if (id < mApps.size()) {
            const WatchSettingsLocal::AppVibro::Style style =
                    presenter->cycleStyle(static_cast<int16_t>(id));
            setStyle(static_cast<int16_t>(id), style);
        }
    }

    if (key == Gui::Config::Button::R2) {
        application().gotoSettingsVibrationScreenNoTransition();
    }
}
