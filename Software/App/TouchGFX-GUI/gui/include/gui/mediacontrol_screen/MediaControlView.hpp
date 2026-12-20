#ifndef MEDIACONTROLVIEW_HPP
#define MEDIACONTROLVIEW_HPP

#include <memory>
#include <optional>

#include <gui_generated/mediacontrol_screen/MediaControlViewBase.hpp>
#include <gui/mediacontrol_screen/MediaControlPresenter.hpp>

// NowPlaying and NowPlayingTracker arrive transitively via the presenter ->
// ModelListener -> Model -> GuiBackendInterface include chain, which is the one
// place the simulator/firmware include paths for shared types are resolved.

class MediaControlView : public MediaControlViewBase
{
public:
    MediaControlView();
    virtual ~MediaControlView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
    virtual void handleKeyEvent(uint8_t key) override;
    virtual void handleTickEvent() override;

    /** Apply a Now Playing snapshot (title, remaining time, progress). */
    void setNowPlaying(const std::shared_ptr<NowPlaying>& np);

protected:
    // Interprets snapshots, key presses and ticks into the pause belief, display
    // title and extrapolated position this view draws. Host-tested; keeps the one
    // stateful, timing-sensitive piece out of the view (see NowPlayingTracker).
    NowPlayingTracker mTracker;

    // Volume mode (Jacob's state machine, final form): the screen opens in
    // playback mode, where Select = next track and Up is a pure switch into
    // volume mode (no previous-track -- the switch replaced it). In volume
    // mode Up = volume DOWN and Select = volume UP, both staying in the
    // mode; Back returns to playback mode, and Back in playback mode exits.
    // Down (play/pause) is the same in both modes.
    bool mVolumeMode = false;

    // Last volume the phone reported (0..1), if it ever has. Shown as a
    // percentage between the volume labels while in volume mode.
    std::optional<float> mVolume;

    // Text stand-ins for volume artwork: the bitmap set has no speaker or
    // volume icons, so these labels are owned by this view (the generated
    // base stays untouched) and sit where the generated icons sit. The left
    // label reads "VOL" in playback mode (Up is the volume switch there)
    // and "VOL -" in volume mode; the right label reads "VOL +" in volume
    // mode, where the generated next-track icon shows in playback mode
    // instead. The generated rewind icon is never shown anymore: Up is no
    // longer the previous-track button.
    touchgfx::TextAreaWithOneWildcard mVolLeftLabel;
    touchgfx::TextAreaWithOneWildcard mVolUpLabel;
    touchgfx::TextAreaWithOneWildcard mVolLevel;
    static const uint16_t VOL_LABEL_SIZE = 12;
    touchgfx::Unicode::UnicodeChar mVolLeftBuffer[VOL_LABEL_SIZE];
    touchgfx::Unicode::UnicodeChar mVolUpBuffer[VOL_LABEL_SIZE];
    static const uint16_t VOL_LEVEL_SIZE = 8;
    touchgfx::Unicode::UnicodeChar mVolLevelBuffer[VOL_LEVEL_SIZE];

    void render();
};

#endif // MEDIACONTROLVIEW_HPP
