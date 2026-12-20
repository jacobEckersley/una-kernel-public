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

    // Indicate the active controls: prev/next (top), play-pause (bottom-left),
    // exit (bottom-right).
    buttons.setL1(Buttons::WHITE);
    buttons.setR1(Buttons::WHITE);
    buttons.setL2(Buttons::AMBER);
    buttons.setR2(Buttons::WHITE);

    // Volume-mode labels, standing where the prev/next icons sit (left is the
    // Up button, right is Select) with the reported level between them. There
    // is no volume artwork in the bitmap set, so these are text; render()
    // shows them only in volume mode and hides them in track mode.
    mVolDownLabel.setPosition(8, 63, 76, 23);
    mVolUpLabel.setPosition(156, 63, 76, 23);
    mVolLevel.setPosition(95, 63, 50, 23);
    touchgfx::TextAreaWithOneWildcard *labels[] =
            {&mVolDownLabel, &mVolUpLabel, &mVolLevel};
    for (auto *label : labels) {
        label->setColor(touchgfx::Color::getColorFromRGB(192, 192, 192));
        label->setLinespacing(0);
        label->setWideTextAction(touchgfx::WIDE_TEXT_WORDWRAP_ELLIPSIS);
        label->setTypedText(touchgfx::TypedText(T_TMP_MONTSERRAT_SEMIBOLD_18));
    }
    mVolDownLabel.setWildcard(mVolDownBuffer);
    mVolUpLabel.setWildcard(mVolUpBuffer);
    mVolLevel.setWildcard(mVolLevelBuffer);
    Unicode::fromUTF8(reinterpret_cast<const uint8_t *>("VOL -"),
            mVolDownBuffer, VOL_LABEL_SIZE);
    Unicode::fromUTF8(reinterpret_cast<const uint8_t *>("VOL +"),
            mVolUpBuffer, VOL_LABEL_SIZE);
    Unicode::snprintf(mVolLevelBuffer, VOL_LEVEL_SIZE, "%s",
            touchgfx::TypedText(T_INITIALTEXT).getText());
    add(mVolDownLabel);
    add(mVolUpLabel);
    add(mVolLevel);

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
            // Up: previous track, or volume DOWN in volume mode (Jacob's map).
            if (mVolumeMode) {
                presenter->volumeDown();
            } else {
                mTracker.onSkip();
                presenter->prevTrack();
            }
            render();
            break;
        case Gui::Config::Button::R1:
            // Select: next track, or volume UP in volume mode (Jacob's map).
            if (mVolumeMode) {
                presenter->volumeUp();
            } else {
                mTracker.onSkip();
                presenter->nextTrack();
            }
            render();
            break;
        case Gui::Config::Button::L1_LONG_PRESS:
            // Holding Up switches to volume mode. The long-press code arrives
            // on release INSTEAD of the click, so the hold never also skips a
            // track or changes the volume on its way here.
            mVolumeMode = true;
            render();
            break;
        case Gui::Config::Button::R1_LONG_PRESS:
            // Holding Select switches back to track mode.
            mVolumeMode = false;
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
            // Back steps out of volume mode first; only in track mode does it
            // leave the player.
            if (mVolumeMode) {
                mVolumeMode = false;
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
    // The top-row controls swap with the mode: prev/next icons in track mode,
    // VOL - / VOL + labels in volume mode, with the reported level between
    // them when the phone has ever sent one.
    rewindIcon.setVisible(!mVolumeMode);
    rewindIcon.invalidate();
    skipIcon.setVisible(!mVolumeMode);
    skipIcon.invalidate();
    mVolDownLabel.setVisible(mVolumeMode);
    mVolDownLabel.invalidate();
    mVolUpLabel.setVisible(mVolumeMode);
    mVolUpLabel.invalidate();
    const bool showLevel = mVolumeMode && mVolume.has_value();
    mVolLevel.setVisible(showLevel);
    if (showLevel) {
        const int percent = static_cast<int>(mVolume.value() * 100.0f + 0.5f);
        Unicode::snprintf(mVolLevelBuffer, VOL_LEVEL_SIZE, "%d%%", percent);
    }
    mVolLevel.invalidate();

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

    time.setVisible(hasTime);
    if (hasTime) {
        int remaining = static_cast<int>(mTracker.durationSec() - mTracker.elapsedSec());
        if (remaining < 0) {
            remaining = 0;
        }
        Unicode::snprintf(timeBuffer, TIME_SIZE, "%d:%02d", remaining / 60, remaining % 60);
    }
    time.invalidate();
}
