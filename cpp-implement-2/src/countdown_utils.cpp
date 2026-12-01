#include "app.h"

namespace pomodorolockcpp {

namespace {

// Auxiliary windows pause the countdown independently. The timer runs again
// only after every window that stopped it has closed. A tray pause is tracked
// separately by g_countdownPaused.
bool g_countdownSettingsPaused = false;
bool g_countdownTaskLogPaused = false;
bool g_countdownEnglishWordLogPaused = false;

bool& PauseFlag(CountdownPauseSource source) {
    switch (source) {
    case CountdownPauseSource::EnglishWordLog:
        return g_countdownEnglishWordLogPaused;
    case CountdownPauseSource::TaskLog:
        return g_countdownTaskLogPaused;
    case CountdownPauseSource::Settings:
    default:
        return g_countdownSettingsPaused;
    }
}

}  // namespace

void PauseCountdownForWindow(CountdownPauseSource source) {
    bool& paused = PauseFlag(source);
    if (paused) {
        return;
    }
    paused = true;
    SyncCountdownTimer();
}

void ResumeCountdownForWindow(CountdownPauseSource source) {
    bool& paused = PauseFlag(source);
    if (!paused) {
        return;
    }
    paused = false;
    SyncCountdownTimer();
}

void ClearCountdownWindowPauses() {
    g_countdownSettingsPaused = false;
    g_countdownTaskLogPaused = false;
    g_countdownEnglishWordLogPaused = false;
}

bool IsCountdownPausedForWindow() {
    return g_countdownSettingsPaused || g_countdownTaskLogPaused ||
           g_countdownEnglishWordLogPaused;
}

}  // namespace pomodorolockcpp
