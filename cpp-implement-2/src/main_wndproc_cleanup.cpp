#include "app.h"

namespace pomodorolockcpp {

// Releases the windows, tray icon, WebView, and chrome-freeze state owned by
// the main window. Kept separate from WndProc so both stay under 100 lines.
void DestroyMainWindowResources() {
    if (g_ignoreWordsWindow && IsWindow(g_ignoreWordsWindow)) {
        DestroyWindow(g_ignoreWordsWindow);
    }
    if (g_settingWindow && IsWindow(g_settingWindow)) {
        DestroyWindow(g_settingWindow);
    }
    if (g_taskLogWindow && IsWindow(g_taskLogWindow)) {
        DestroyWindow(g_taskLogWindow);
    }
    if (g_englishWordLogWindow && IsWindow(g_englishWordLogWindow)) {
        DestroyWindow(g_englishWordLogWindow);
    }
    if (g_countDownWindow && IsWindow(g_countDownWindow)) {
        DestroyWindow(g_countDownWindow);
    }
    Shell_NotifyIconW(NIM_DELETE, &g_trayIcon);
    DestroyMainWebView();
    UnfreezeChromeOnExit();
    g_mainWindow = nullptr;
    g_countDownWindow = nullptr;
    g_ignoreWordsWindow = nullptr;
}

}  // namespace pomodorolockcpp
