#include "app.h"

namespace pomodorolockcpp {

// The tray and each auxiliary window stop the countdown independently. The
// timer runs only when the countdown is visible and neither of them stopped it.
void SyncCountdownTimer() {
    if (!g_countDownWindow || !IsWindow(g_countDownWindow)) {
        return;
    }
    KillTimer(g_countDownWindow, kCountDownTimerId);
    if (!g_countdownPaused && !IsCountdownPausedForWindow() &&
        IsWindowVisible(g_countDownWindow)) {
        SetTimer(g_countDownWindow, kCountDownTimerId,
                 TestIntervalMs(kTestCountdownTickMsEnv, kCountdownTickMs), nullptr);
    }
}

}  // namespace pomodorolockcpp
