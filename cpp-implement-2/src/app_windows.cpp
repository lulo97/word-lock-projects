#include "app.h"

namespace wordlock {

void ShowMainWindow() {
    StopCountdown();
    if (g_mainWindow && IsWindow(g_mainWindow)) {
        const TaskType task = GetNextTaskType();

        if (g_mainWebViewInitialized && g_mainViewController) {
            // Start the next navigation before exposing the native window. A
            // stale NavigationCompleted from the previous document can no
            // longer make the old task visible with the new theme.
            g_mainViewController->put_IsVisible(FALSE);
            NavigateMainToTask(task);
        }

        ShowWindow(g_mainWindow, SW_MAXIMIZE);
        BringWindowToForeground(g_mainWindow);
        SyncChromeFreeze();

        // The first WebView still needs its parent window to be shown before
        // controller creation; keep that separate from task navigation.
        if (!g_mainWebViewInitialized) {
            g_mainWebViewInitialized = true;
            g_currentTask = task;
            InitializeMainWebView(g_mainWindow);
        }
    }
}

void NotifyActiveViewHide() {
    if (!g_mainViewController) {
        return;
    }
    ComPtr<ICoreWebView2> webView;
    if (SUCCEEDED(g_mainViewController->get_CoreWebView2(&webView)) && webView) {
        webView->PostWebMessageAsJson(L"{\"type\":\"app:hide\"}");
    }
}

void ToggleMainWindow() {
    if (g_mainWindow && IsWindow(g_mainWindow) && IsWindowVisible(g_mainWindow)) {
        StartCountdown();
    } else {
        ShowMainWindow();
    }
}

void QuitApp() {
    g_isQuitting = true;
    if (g_mainWindow && IsWindow(g_mainWindow)) {
        DestroyWindow(g_mainWindow);
    } else {
        PostQuitMessage(0);
    }
}

void HideSettingsWindows() {
    if (g_settingWindow && IsWindow(g_settingWindow)) {
        ShowWindow(g_settingWindow, SW_HIDE);
    }
    if (g_ignoreWordsWindow && IsWindow(g_ignoreWordsWindow)) {
        ShowWindow(g_ignoreWordsWindow, SW_HIDE);
    }
    // Closing settings resumes the timer only if the user did not stop the
    // countdown from the tray menu.
    ResumeCountdownForSettings();
}

void UpdateWebViewBounds(HWND hwnd, ComPtr<ICoreWebView2Controller>& controller) {
    if (!controller) {
        return;
    }
    RECT bounds{};
    GetClientRect(hwnd, &bounds);
    controller->put_Bounds(bounds);
}

}  // namespace wordlock
