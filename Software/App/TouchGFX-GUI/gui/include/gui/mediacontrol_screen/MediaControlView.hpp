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

    // Three-state button layout (Jacob's design, Dec 20, 2026). The player
    // opens in ModeSelect -- the main screen as it always was (progress,
    // title, artist, duration) -- where Up and Select are pure mode
    // switches that send nothing: Up enters the Volume state, Select
    // enters the Track state. In the Volume state Up/Select become the
    // volume buttons (Up = volume down, Select = volume up); in the Track
    // state they become the track buttons (Up = previous, Select = next).
    // Back returns from Volume/Track to ModeSelect, and from ModeSelect
    // exits the player. Down (play/pause) is the same in every state.
    enum class Mode {
        ModeSelect,
        Volume,
        Track,
    };
    Mode mMode = Mode::ModeSelect;

    // Last volume the phone reported (0..1), if it ever has. Shown as a
    // percentage next to the volume labels while in the Volume state.
    std::optional<float> mVolume;

    // Text labels for Up/Select in the ModeSelect and Volume states: the
    // bitmap set has no speaker or volume artwork, so these labels are
    // owned by this view (the generated base stays untouched) and sit
    // where the generated prev/next icons sit. The icons themselves are
    // shown only in the Track state, where Up/Select are prev/next again.
    //   Left label:  "VOL" (ModeSelect: Up enters Volume),
    //                "VOL -" (Volume: Up lowers the volume)
    //   Right label: "TRACK" (ModeSelect: Select enters Track),
    //                "VOL +" (Volume: Select raises the volume)
    touchgfx::TextAreaWithOneWildcard mLeftLabel;
    touchgfx::TextAreaWithOneWildcard mRightLabel;
    touchgfx::TextAreaWithOneWildcard mVolLevel;
    static const uint16_t SIDE_LABEL_SIZE = 12;
    touchgfx::Unicode::UnicodeChar mLeftBuffer[SIDE_LABEL_SIZE];
    touchgfx::Unicode::UnicodeChar mRightBuffer[SIDE_LABEL_SIZE];
    static const uint16_t VOL_LEVEL_SIZE = 8;
    touchgfx::Unicode::UnicodeChar mVolLevelBuffer[VOL_LEVEL_SIZE];

    void render();
};

#endif // MEDIACONTROLVIEW_HPP
