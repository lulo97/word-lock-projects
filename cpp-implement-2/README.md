# PomodoroLockCpp

A C++/Win32 tray application that locks the active task screen between countdowns.
Task screens are hosted in WebView2 and call native services (SQLite, settings, TTS,
Chrome freeze) through an injected `window.app` bridge.

## Windows

- **MainWindow** — WebView2 client area that navigates directly to the next enabled task:
  - `english.html` → `englishInfo.html` after the typed word matches.
  - `japanese.html` → `japaneseInfo.html` after the typed romaji matches.
  - `mcq.html` → `mcqResult.html` after an option is chosen; MCQ screens include a chat sidebar.
  - `dumbbell.html` — live camera stage, pose overlay, and two 10-rep counters.
  - `squat.html` — live camera stage and YOLO-based squat counting.
  - `alphabet.html` — trace one hiragana stroke by stroke; strokes are scored on release and
    **Enter** finishes the task once the score reaches 70%.
  - Info/result screens render database rows via `info-render.js` and share `ui.css` +
    `themes.css`. **Enter** exits the task back to the countdown.
- **CountDownWindow** — frameless `100x50`, 50% alpha, bottom-right of the primary monitor's
  work area. Counts down from the configured 1–3600 second interval.
- **SettingWindows** — full Settings UI with task toggles, countdown/volume controls,
  workout inference device selection, Chrome freeze, auto-start, auto-theme, theme picker,
  and an Ignore Words editor. Hidden at startup; opened from **Tray → Settings**.
- **IgnoreWordsWindows** — English/Japanese/Alphabet tabs with per-tab drafts, host-side
  validation, duplicate retention, and persistence to `settings.json`.
- **TaskLogWindow** — shows the task log / daily report. Opened from **Tray → Task log**;
  while open it pauses the countdown.
- **EnglishWordLogWindow** — shows today's English word log. Opened from
  **Tray → English word log today**; while open it pauses the countdown.

The app is per-monitor DPI-aware; window sizes are kept in logical pixels and scaled
automatically.

## Window flow

- **First launch:** only **CountDownWindow** is visible.
- When the countdown reaches 0, MainWindow opens with the next enabled task.
- **Left-clicking the tray icon** toggles between MainWindow and the countdown.
- **Tray menu:** Show App, Pause/Resume Countdown, Settings, Task log, English word log today,
  and Quit.
- **Closing MainWindow** hides it and restarts the countdown.
- **Tray → Settings** shows SettingWindows. Closing it only hides it and reverts any
  unconfirmed theme preview.
- **Tray → Task log / English word log today** opens the corresponding window and pauses the
  countdown while it is open.
- **Confirm** in Settings saves settings, resets task rotation/selection state as configured,
  syncs Chrome freeze and auto-start, rebroadcasts the theme, hides secondary windows, and
  hides MainWindow.
- **Cancel** in Settings rebroadcasts the saved theme and hides Settings/Ignore Words.
- **Tray → Quit** unfreezes Chrome, removes the tray icon, and exits completely.

## Project structure

```text
.
├── src/                  # C++ app code and WebView assets
│   ├── config/           # Centralized config/constants and WebView boot config
│   ├── selection/        # Task/content selection logic
│   ├── settings/         # Settings window UI
│   ├── task_log/         # Task log window UI
│   ├── english_word_log/ # English word log window UI
│   ├── english/          # English task pages
│   ├── japanese/         # Japanese task pages
│   ├── mcq/              # MCQ task pages
│   ├── alphabet/         # Japanese alphabet drawing task
│   ├── workout/          # Shared workout/pose/YOLO pipeline
│   ├── dumbbell/         # Dumbbell task
│   ├── squat/            # Squat task
│   └── ui/               # Shared CSS/JS (themes, info render, chat, etc.)
├── tests/                # Catch2 tests (unit_*.cpp and [runtime] app tests)
├── vendor/               # Third-party assets/models (ONNX, MediaPipe, JSON)
├── build.bat             # Configure/build with Ninja + vcpkg
├── test.bat              # Build and run CTest
├── build-release.bat     # Build release package
├── package-release.ps1   # Release packaging script
└── CMakeLists.txt
```

## Task screen flow

- Database rows are seeded with English `apple`, MCQ `1+1=?` (answer `2`), and Japanese
  `桜` (`sakura`).
- **English:** type the displayed word (case-insensitive) to open its info screen after 300 ms.
- **Japanese:** type the displayed romaji to open its info screen after 300 ms.
- **Multiple choice:** choose an option once; the result screen compares the selected index
  with `correct_answer_idx`.
- **Dumbbell:** each arm needs 10 confirmed reps (20 total); completion shows `Training done`
  and exits after 300 ms. The default backend is YOLO11-Pose on ONNX Runtime WebGPU, with a
  WASM/CPU fallback; the status area shows the model file, active device, GPU name, and live
  VRAM usage (summed across the app's process tree via PDH, so WebView2 GPU-process memory is
  included). WebView2 is launched with `--force_high_performance_gpu`, and ORT requests a
  high-performance WebGPU adapter, so a discrete NVIDIA GPU is preferred over the
  integrated one. Switch `BACKEND` in `pose-select.js` to `'mediapipe'` to use MediaPipe instead.
  The tracker still exposes `window.__dumbbellTest.feedPose(left, right, null, now)` for
  synthetic poses.
- **Squat:** YOLO-based squat counting workout task. It uses the shared workout pose/YOLO
  pipeline and can be enabled from Settings.
- **Japanese alphabet:** 46 hiragana are seeded into `japanese_draw_unit` from KanjiVG SVG stroke
  paths. One character is chosen at a time (least practised first, with randomness), and the
  WebView canvas scores stroke accuracy and whole-shape overlap locally. Romaji and an example
  word stay on screen while drawing. Strokes can be undone (`Backspace` / `Ctrl+Z`), cleared
  (`Delete`), and the guide outline toggled (`G`).
- **Enter** on any info/result screen exits to the countdown, advancing the theme first when
  `autoTheme` is enabled.
- English and Japanese info screens show the word's most common part of speech
  (`noun`, `verb`, `adjective`, ...) from the `part_of_speech` column. Older databases get the
  column added automatically on startup, defaulting existing rows to `noun`.
- The `svg_icon` column stores a wordless SVG illustration rendered as a small decorative image
  on the info screens. Rows without an icon simply show no image. The column is added
  automatically on startup.

## Native services

- Settings persist to `%USERPROFILE%\pomodoro_lock_cpp\settings.json`; SQLite data lives in
  `%USERPROFILE%\pomodoro_lock_cpp\pomodoro_lock_cpp.db`. The separate folder and database
  name keep this app isolated from the Electron `PomodoroLock` app.
- Ignore words are filtered case-insensitively from random English and Japanese queries. The
  Alphabet tab adds single-character Japanese draw unit entries that are excluded from the alphabet task.
- Speech posts `{"input","lang","voice":"female"}` to `http://127.0.0.1:8080/tts`; when the
  server is unavailable, automatic speech stays quiet while button clicks show an error.
- Successful speech is cached in the `tts_cache` table as un-gained OGG bytes, keyed by
  `(lang, voice, trimmed text)`. On every read the cache decodes OGG back to WAV with `ffmpeg.exe`
  (PATH) and applies the current master volume, so changing volume does not serve stale loudness.
  `ffmpeg` compresses a ~46 KB WAV to ~9 KB OGG in testing; a 200 MB LRU cap prunes old rows.
  Cache hits work offline, and speech still works uncached if `ffmpeg` is missing.
- Chrome freeze records each PID's start time before `NtSuspendProcess`, refreezes every
  2 seconds, resumes on disable/exit, and resumes leftovers on the next startup.
- Auto-start writes `HKCU\Software\Microsoft\Windows\CurrentVersion\Run\PomodoroLockCpp`,
  preferring `PORTABLE_EXECUTABLE_FILE`, and respects `StartupApproved\Run`. A legacy C++
  `PomodoroLock` entry is removed only when it points at this executable.

## Environment flags

- `POMODOROLOCKCPP_USE_TEST_DATA=1` — in-memory SQLite and in-memory settings defaults.
- `POMODOROLOCKCPP_CHROME_FREEZE_MOCK=1` — disables the single-instance mutex and Chrome freeze.
- `POMODOROLOCKCPP_TTS_MOCK=1` — replaces the network call with a short synthetic WAV; `fail` simulates an
  offline TTS server.
<!--
- `POMODOROLOCKCPP_TTS_TEST_FORCE_MOCK=1` — forces the TTS cache integration test down its mock branch
  even when port 8080 is listening.
-->
- Test TTS is always mocked; the real 8080 server probe in `tests/tts_cache_integration.cpp` is
  commented out.
- `POMODOROLOCKCPP_TEST_MODE=1` — enables test hooks (message log, DOM dump, command script, and
  per-process window class suffixes). The harness in `tests/support/app_harness.h` sets these for
  every runtime test:
  - `POMODOROLOCKCPP_TEST_MESSAGE_LOG_FILE` — appends each host message type to this file.
  - `POMODOROLOCKCPP_TEST_DOM_DUMP_FILE` / `POMODOROLOCKCPP_TEST_COMMAND_FILE` — writes a one-shot DOM snapshot
    and runs the supplied JavaScript inside the WebView.
  - `POMODOROLOCKCPP_TEST_HOME` — data directory used when `POMODOROLOCKCPP_USE_TEST_DATA` is off, which makes
    settings/database persistence testable.
  - `POMODOROLOCKCPP_TEST_FREEZE_INTERVAL_MS` / `POMODOROLOCKCPP_TEST_COUNTDOWN_TICK_MS` — shorten the 2 s
    Chrome-freeze and 1 s countdown timers so negative checks stay fast.
  - `POMODOROLOCKCPP_TEST_SINGLE_INSTANCE=1` — opts into the single-instance mutex when test mode is on;
    `POMODOROLOCKCPP_TEST_SINGLE_INSTANCE_NAME` gives each test pair its own mutex name.

## Build

Dependencies are declared in `vcpkg.json` (`webview2`, `sqlite3`, `catch2`). Build with one
command from this folder:

```bat
build.bat
```

`build.bat` finds CMake/Ninja/MSVC, configures `build/` with the Ninja generator and vcpkg
toolchain when needed, and builds Release. The build output is placed directly in `build/`
(for example `build\PomodoroLockCpp.exe`), with WebView assets, DLLs, and model/runtime files
copied next to the executable.

Equivalent manual configure/build flow (adjust paths for your environment):

```powershell
cmake -S . -B build -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  "-DCMAKE_TOOLCHAIN_FILE=C:/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake" `
  -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build build
```

Stroke data for the alphabet task is generated once with
`python tools/build_japanese_draw_unit_seed.py` (requires internet) and committed as
`src/japanese_draw_unit_seed_data.cpp`. Stroke shapes are derived from
[KanjiVG](https://kanjivg.tagaini.net/) by Ulrich Apel, licensed under
[CC BY-SA 3.0](https://creativecommons.org/licenses/by-sa/3.0/).

## Release packaging

Create a distributable Windows 11 x64 package with:

```bat
build-release.bat
```

This runs `package-release.ps1`, builds Release, assembles `release/PomodoroLockCpp/`,
and creates `release/PomodoroLockCpp-win11-x64.zip`. The package includes the executable,
WebView assets, ONNX/MediaPipe runtime files, and required DLLs.

## Configuration policy

`src/config/` is the single source of truth for hardcoded/configurable values. Do not add magic numbers,
feature flags, paths, timeouts, labels, or other tunables inline in C++ or JS code. Add them to
`src/config/` (for example `config.h`, `numeric.cpp`, `flags.cpp`, `registry.cpp`, `webview_config.cpp`)
and reference them from there.

WebView JS receives config through `window.appConfig`, which is injected by `BuildBootScript()` from
`src/config/webview_config.cpp`. JS code should read values from `window.appConfig` instead of declaring
local config constants.

## Run

```powershell
.\build\PomodoroLockCpp.exe
```

The WebView2 Runtime is normally preinstalled on Windows 11. If it is missing, install the
Microsoft WebView2 Runtime before launching.

## Tests

Tests use Catch2 and CTest. Each `.cpp` file directly in `tests/` is registered as its own test
case. Build the app and run every test with:

```bat
test.bat
```

Run one test file with:

```bat
test.bat tests\settings_window_shows_settings_text.cpp
```

Every test case that launches the real executable carries the `[runtime]` tag. CTest gives those
a 30s timeout and a shared `desktop` resource lock so window/focus tests never run in parallel;
all other tests get 10s. The pure-logic checks live in `unit_*.cpp` and can be run alone with:

```bat
ctest --test-dir build -C Release -R "^unit_" --output-on-failure
```

Runtime tests share `tests/support/app_harness.h`, which sets the test environment, launches the
app in a job object, polls for messages/windows instead of sleeping, and removes its temp directory
on exit.

Runtime tests launch `PomodoroLockCpp.exe` in isolated test mode and exercise the real windows and
WebView2 views: settings confirm, theme swapping, input focus, word progress, Chrome freeze scope,
ignore-word persistence, single-instance behaviour, countdown dragging/foreground/theme, and the
`https://app/` 403 traversal guard.
