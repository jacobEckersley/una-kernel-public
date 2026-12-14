# UNA Watch — custom kernel feature list

Jacob's own feature set for a custom branch off the UNA kernel main.
Kernel source: ~/workspace/una-watch/una-kernel-public (UNAWatch/una-kernel-public, MIT)
Plan (Jacob, Dec 14, 2026): collect all ideas first, then create ONE branch carrying the full set, spec each feature, build, and flash with the official firmware as the rollback.
Status column checked Dec 14, 2026 against the kernel source, SDK docs, UNA's FAQ, and reviews.

## Features

1. **Alarm that goes off and buzzes like the phone alarm** — PARTIAL today
   - Stock watch Alarm app: per-alarm effect (beep / vibrate / both), but the pattern is 3 short bursts (750 ms × 3) and then it stops; snooze re-fires after 5 min, up to 5 times. A phone alarm keeps going until dismissed.
   - Phone alarms forwarded to the watch get a plain notification buzz, not alarm treatment (notifications carry appId + category; no ALARM category exists).
   - Original qualm (Dec 14): "i dont like how the watch does buzz when my alarms go off on my phone."
   - CONFIRMED (Jacob, Dec 14, 2026): option (b) — when his PHONE alarm goes off, the watch should give it the full alarm treatment: go off and buzz like the phone alarm itself (persistent ringing + stop/snooze on the watch), not a plain notification buzz.
   - Fix shape: in the kernel notification path, detect incoming phone-alarm notifications and route them to alarm-grade ringing instead of the notification popup buzz. Detection note: PhoneNotification has no ALARM category, so the watch-side signal is the source appId (the phone's Clock package, e.g. com.google.android.deskclock / Samsung clock) — confirm what appId Jacob's phone actually sends when spec'ing.

2. **Sleep tracking** — DOESN'T EXIST in stock
   - UNA's own FAQ lists Sleep Tracking (Light/REM/Deep) as a possible future addition only.
   - Community apps already cover part of it: Slumber (sleep duration + bedtime comparison, on-watch, no stages) and HabitLab (recovery score from overnight HRV + resting HR).
   - Kernel has the sensors (accelerometer + optical HR) and a DailyHealth service, so a built-in version is feasible. Open choice: install Slumber vs build our own (with stages?) into the branch.

3. **Rollerblading + Beat Saber workout modes** — DON'T EXIST
   - Stock activities: Running, Hiking, Cycling, Treadmill, generic Workout. No rollerblading, no VR/rhythm mode.
   - Build shape (app-level, SDK): rollerblading = fork of Cycling (GPS speed/distance, skating FIT sport); Beat Saber = fork of Workout (indoor, HR + duration, IMU arm-motion intensity).

4. **Music playback that actually works** — EXISTS BUT SHAKY
   - Kernel has media control (play/pause/skip/volume commands) and a Now Playing screen, but the now-playing pipeline is built on Apple's Media Service (AMS); Jacob is on Android, where the path is weaker — likely why it doesn't work for him.
   - TO SCOPE: his exact symptoms (no track info? controls dead? drops?) before this can be specced.

5. **Theme colors** — DON'T EXIST
   - WatchSettings has no theme/accent field at all (only units, notification on/off, HR zones, daily goals, height/weight). GUI colors are baked into the system screens.
   - Build shape: add a theme setting (accent color choices) + thread it through the GUI screens/watch faces.

6. **A real notification center** — PARTIAL
   - The kernel already stores notifications as a full list (title, body, source app, read/shown state per PhoneNotification), but the watch UI only shows counts/popups — no browsable history; once you've read one it's gone (reviewers note the same).
   - Build shape: GUI work — a scrollable notification list that opens each notification's full text. The data layer needs no changes.

## Layers at a glance

- Kernel/GUI work: 1, 4, 5, 6 (and 2 if built in rather than installed)
- App-level (SDK .uapp): 3, and 2 via Slumber/HabitLab if he takes the install route
