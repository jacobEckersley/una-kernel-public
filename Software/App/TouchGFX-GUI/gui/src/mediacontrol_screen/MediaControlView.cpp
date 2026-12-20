#include <gui/mediacontrol_screen/MediaControlView.hpp>
#include <gui/common/GuiConfig.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <touchgfx/Color.hpp>
#include <touchgfx/Unicode.hpp>

namespace {
// Progress line geometry (mirrors the generated background line: start x = 4,
// end x = 186, drawn at y = 4 within the 190 px wide widget).
constexpr int kProgLineY = 4;
constexpr int kProgStartX = 4;
constexpr int kProgSpanX = 182;  // 186 - 4

// Ticks in one second, used to advance elapsed locally while playing.
constexpr uint32_t kTicksPerSecond = GUI_CONFIG_MS_2_TICKS(1000);
}

MediaControlView::MediaControlView()
    : mTracker(kTicksPerSecond)
{

}

void MediaControlView::setupScreen()
{
    MediaControlViewBase::setupScreen();

    // The title starts scrolling only after 0.5s. The widget counts in ticks, so
    // the tick-rate conversion lives here, not in the widget.
    title.setScrollPauseTicks(GUI_CONFIG_MS_2_TICKS(500));

    // Indicate the active controls: mode switches / state buttons (top),
    // play-pause (bottom-left), back/exit (bottom-right).
    buttons.setL1(Buttons::WHITE);
    buttons.setR1(Buttons::WHITE);
    buttons.setL2(Buttons::AMBER);
    buttons.setR2(Buttons::WHITE);

    // Side labels: these stand where the generated prev/next icons sit
    // (the Up and Select sides) and say what those buttons do in the
    // ModeSelect and Volume states. There is no volume artwork in the
    // bitmap set, so these are text; render() sets their wording and
    // visibility per the current state. In the Track state the labels
    // hide and the generated icons take their place.
    mLeftLabel.setPosition(8, 63, 76, 23);
    mRightLabel.setPosition(156, 63, 76, 23);
    touchgfx::TextAreaWithOneWildcard *labels[] =
            {&mLeftLabel, &mRightLabel};
    for (auto *label : labels) {
        label->setColor(touchgfx::Color::getColorFromRGB(192, 192, 192));
        label->setLinespacing(0);
        label->setWideTextAction(touchgfx::WIDE_TEXT_WORDWRAP_ELLIPSIS);
        label->setTypedText(touchgfx::TypedText(T_TMP_MONTSERRAT_SEMIBOLD_18));
    }
    mLeftLabel.setWildcard(mLeftBuffer);
    mRightLabel.setWildcard(mRightBuffer);
    Unicode::fromUTF8(reinterpret_cast<const uint8_t *>("VOL"),
            mLeftBuffer, SIDE_LABEL_SIZE);
    Unicode::fromUTF8(reinterpret_cast<const uint8_t *>("TRACK"),
            mRightBuffer, SIDE_LABEL_SIZE);
    add(mLeftLabel);
    add(mRightLabel);

    // Big volume readout: centered over the block the track info
    // occupies (title ~84, progress 116, artist 130, time 158), in the
    // 60 pt semibold at the same 66 px height the home clock gives it.
    // Hidden outside the Volume state; render() fills and shows it.
    mBigVolume.setPosition(20, 100, 200, 66);
    mBigVolume.setColor(touchgfx::Color::getColorFromRGB(255, 255, 255));
    mBigVolume.setLinespacing(0);
    mBigVolume.setTypedText(touchgfx::TypedText(T_TMP_SEMIBOLD_60));
    mBigVolume.setWildcard(mBigVolumeBuffer);
    Unicode::fromUTF8(reinterpret_cast<const uint8_t *>("--%"),
            mBigVolumeBuffer, BIG_VOLUME_SIZE);
    mBigVolume.setVisible(false);
    add(mBigVolume);

    // The player always opens on the mode-select screen.
    mMode = Mode::ModeSelect;

    render();   // initial play/pause glyph + empty progress
}

void MediaControlView::tearDownScreen()
{
    MediaControlViewBase::tearDownScreen();
}

void MediaControlView::handleKeyEvent(uint8_t key)
{
    switch (key) {
        case Gui::Config::Button::L1:
            // Up: on the mode-select screen a pure switch into the Volume
            // state (sends nothing). In the Volume state it is volume
            // down; in the Track state, previous track.
            switch (mMode) {
                case Mode::ModeSelect:
                    mMode = Mode::Volume;
                    break;
                case Mode::Volume:
                    presenter->volumeDown();
                    break;
                case Mode::Track:
                    mTracker.onSkip();
                    presenter->prevTrack();
                    break;
            }
            render();
            break;
        case Gui::Config::Button::R1:
            // Select: on the mode-select screen a pure switch into the
            // Track state (sends nothing). In the Volume state it is
            // volume up; in the Track state, next track.
            switch (mMode) {
                case Mode::ModeSelect:
                    mMode = Mode::Track;
                    break;
                case Mode::Volume:
                    presenter->volumeUp();
                    break;
                case Mode::Track:
                    mTracker.onSkip();
                    presenter->nextTrack();
                    break;
            }
            render();
            break;
        case Gui::Config::Button::L2:
            // Send the command for the target state; the tracker flips the belief
            // optimistically so the bar/glyph react at once.
            if (mTracker.onTogglePause()) {
                presenter->pause();
            } else {
                presenter->play();
            }
            render();
            break;
        case Gui::Config::Button::R2:
            // Back returns from the Volume/Track states to the mode-select
            // screen; only there does it leave the player.
            if (mMode != Mode::ModeSelect) {
                mMode = Mode::ModeSelect;
                render();
            } else {
                presenter->exit();
            }
            break;
        default:
            break;
    }
}

void MediaControlView::handleTickEvent()
{
    // The tracker advances the position while playing and reports when it moved.
    if (mTracker.onTick()) {
        render();
    }
}

void MediaControlView::setNowPlaying(const std::shared_ptr<NowPlaying>& np)
{
    mTracker.onSnapshot(np.get());

    // Snapshots are partial: keep the last volume the phone reported rather
    // than clearing it whenever an update carries something else.
    if (np && np->volume.has_value()) {
        mVolume = np->volume;
    }

    // Top line: track title, or the player name when the track has no title (the
    // artist has its own line below). The scrolling widget centers it or marquees
    // it if it does not fit.
    const std::string& track = !mTracker.trackTitle().empty()
            ? mTracker.trackTitle() : mTracker.playerName();
    title.setText(track.c_str());

    // Bottom line: artist (center-aligned, auto-ellipsis in the base; no scroll).
    Unicode::fromUTF8(
            reinterpret_cast<const uint8_t*>(mTracker.trackArtist().c_str()),
            artistBuffer, ARTIST_SIZE);
    // fromUTF8 does not append a terminator when the source fills the buffer, so
    // a too-long artist would render past the array as garbage. Force a terminator.
    artistBuffer[ARTIST_SIZE - 1] = 0;
    artist.invalidate();

    render();
}

void MediaControlView::render()
{
    // The top row always shows what Up and Select currently do. In the
    // Track state those are the generated prev/next icons. In the other
    // two states text labels take their place (no volume artwork exists
    // in the bitmap set): on the mode-select screen "VOL" (Up enters the
    // Volume state) and "TRACK" (Select enters the Track state); in the
    // Volume state "VOL -" / "VOL +" (Up lowers, Select raises).
    const bool inTrack = (mMode == Mode::Track);
    const bool inVolume = (mMode == Mode::Volume);
    rewindIcon.setVisible(inTrack);
    rewindIcon.invalidate();
    skipIcon.setVisible(inTrack);
    skipIcon.invalidate();
    if (!inTrack) {
        Unicode::fromUTF8(reinterpret_cast<const uint8_t *>(
                inVolume ? "VOL -" : "VOL"), mLeftBuffer, SIDE_LABEL_SIZE);
        Unicode::fromUTF8(reinterpret_cast<const uint8_t *>(
                inVolume ? "VOL +" : "TRACK"), mRightBuffer, SIDE_LABEL_SIZE);
    }
    mLeftLabel.setVisible(!inTrack);
    mLeftLabel.invalidate();
    mRightLabel.setVisible(!inTrack);
    mRightLabel.invalidate();
    // In the Volume state the track info makes room for the phone's
    // volume (Jacob, Dec 20, 2026): title, artist, progress and the
    // remaining time hide, and the big readout shows the reported
    // level -- "--%" until the phone has ever sent one. It refreshes
    // here on every render, so a fresh Now Playing after a volume
    // press updates it live. Leaving the state restores the track
    // info; the level appears nowhere else.
    title.setVisible(!inVolume);
    title.invalidate();
    artist.setVisible(!inVolume);
    artist.invalidate();
    background.setVisible(!inVolume);
    progress.setVisible(!inVolume);
    mBigVolume.setVisible(inVolume);
    if (inVolume) {
        if (mVolume.has_value()) {
            const int percent = static_cast<int>(mVolume.value() * 100.0f + 0.5f);
            Unicode::snprintf(mBigVolumeBuffer, BIG_VOLUME_SIZE, "%d%%", percent);
        } else {
            Unicode::fromUTF8(reinterpret_cast<const uint8_t *>("--%"),
                    mBigVolumeBuffer, BIG_VOLUME_SIZE);
        }
    }
    mBigVolume.invalidate();

    // Play/pause glyph reflects the action the button performs: the play
    // triangle when paused (press to play), the pause bars when playing.
    const bool paused = mTracker.paused();
    playIcon.setVisible(paused);
    playIcon.invalidate();
    pauseIcon.setVisible(!paused);
    pauseIcon.invalidate();

    const bool hasTime = mTracker.hasTime();

    float fraction = 0.0f;
    if (hasTime) {
        fraction = mTracker.elapsedSec() / mTracker.durationSec();
        if (fraction < 0.0f) {
            fraction = 0.0f;
        }
        if (fraction > 1.0f) {
            fraction = 1.0f;
        }
    }
    progress.setEnd(kProgStartX + static_cast<int>(fraction * kProgSpanX), kProgLineY);
    // Repaint the full-width background line as well: when the bar shrinks (e.g. a
    // new track resets elapsed) invalidating only the shorter active line leaves
    // the old, longer segment on screen. The background strip clears those pixels.
    background.invalidate();
    progress.invalidate();

    time.setVisible(hasTime && !inVolume);
    if (hasTime) {
        int remaining = static_cast<int>(mTracker.durationSec() - mTracker.elapsedSec());
        if (remaining < 0) {
            remaining = 0;
        }
        Unicode::snprintf(timeBuffer, TIME_SIZE, "%d:%02d", remaining / 60, remaining % 60);
    }
    time.invalidate();
}
