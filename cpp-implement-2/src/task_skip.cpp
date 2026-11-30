#include "app.h"

namespace pomodorolockcpp {

void AdvanceTheme() {
    g_settings.theme = NextThemeId(g_settings.theme);
    SaveSettings();
    BroadcastTheme(g_settings.theme);
}

void FinishCurrentTask() {
    AppendTestMessageLog(L"test:task-finish");

    // The old task must not be shown again while the next theme is broadcast.
    // The one-line mode switch chooses hide-only or full teardown.
    SuspendMainWebViewForTaskChange();

    if (g_settings.autoTheme) {
        AdvanceTheme();
    }
    StartCountdown();
}

}  // namespace pomodorolockcpp
