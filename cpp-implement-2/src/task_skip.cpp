#include "app.h"

namespace pomodorolockcpp {

namespace {
bool g_closeRequestPending = false;
}

void AdvanceTheme() {
    g_settings.theme = NextThemeId(g_settings.theme);
    SaveSettings();
    BroadcastTheme(g_settings.theme);
}

void CancelCloseRequest() {
    if (!g_closeRequestPending) return;
    g_closeRequestPending = false;
    if (g_mainWindow) KillTimer(g_mainWindow, kCloseFallbackTimerId);
}

// True once per request. The first of "page reply" or "timer" wins.
bool ConsumeCloseRequest() {
    if (!g_closeRequestPending) return false;
    CancelCloseRequest();
    return true;
}

void OnCloseFallbackTimer() {
    if (ConsumeCloseRequest()) FinishCurrentTask();
}

// X button: ask the page first. A done page logs itself and sends app:exitInfo;
// a not-done page replies app:skipInfo. No reply in time means plain skip.
void RequestCloseCurrentTask() {
    if (g_closeRequestPending) return;
    ComPtr<ICoreWebView2> webView;
    if (g_mainViewController && g_mainWindow &&
        SUCCEEDED(g_mainViewController->get_CoreWebView2(&webView)) && webView &&
        SetTimer(g_mainWindow, kCloseFallbackTimerId, kCloseFallbackMs, nullptr)) {
        g_closeRequestPending = true;
        webView->PostWebMessageAsJson(L"{\"type\":\"app:requestClose\"}");
        return;
    }
    FinishCurrentTask();
}

void FinishCurrentTask() {
    CancelCloseRequest();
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
