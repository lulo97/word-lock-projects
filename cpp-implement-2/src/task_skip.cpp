#include "app.h"

namespace wordlock {

void AdvanceTheme() {
    g_settings.theme = NextThemeId(g_settings.theme);
    SaveSettings();
    BroadcastTheme(g_settings.theme);
}

void FinishCurrentTask() {
    AppendTestMessageLog(L"test:task-finish");

    // The old task must not be shown again while the next theme is broadcast.
    // Keeping the controller hidden also covers delayed navigation callbacks
    // from the page that is being left.
    if (g_mainViewController) {
        g_mainViewController->put_IsVisible(FALSE);
    }

    if (g_settings.autoTheme) {
        AdvanceTheme();
    }
    StartCountdown();
}

}  // namespace wordlock
