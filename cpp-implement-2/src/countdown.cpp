#include "app.h"

namespace wordlock {

void StopCountdown() {
    g_countdownPaused = false;
    g_countdownSettingsPaused = false;
    if (g_countDownWindow && IsWindow(g_countDownWindow)) {
        KillTimer(g_countDownWindow, kCountDownTimerId);
        ShowWindow(g_countDownWindow, SW_HIDE);
    }
}

void StartCountdown() {
    g_countdownPaused = false;
    g_countdownSettingsPaused = false;
    g_countdownSeconds = std::clamp(g_settings.countdownSeconds,
                                    kCountdownMinSeconds, kCountdownMaxSeconds);

    if (!g_isQuitting) {
        NotifyActiveViewHide();
    }
    HideSettingsWindows();
    if (g_mainWindow && IsWindow(g_mainWindow)) {
        ShowWindow(g_mainWindow, SW_HIDE);
        SyncChromeFreeze();
    }
    if (g_countDownWindow && IsWindow(g_countDownWindow)) {
        SyncCountdownTimer();
        ApplyCountDownPosition(g_countDownWindow);
        ShowWindow(g_countDownWindow, SW_SHOW);
        UpdateWindow(g_countDownWindow);
    }
}

void PauseCountdown() {
    if (!g_countDownWindow || !IsWindow(g_countDownWindow) ||
        !IsWindowVisible(g_countDownWindow)) {
        return;
    }
    g_countdownPaused = true;
    SyncCountdownTimer();
}

void ResumeCountdown() {
    if (!g_countDownWindow || !IsWindow(g_countDownWindow) || !g_countdownPaused) {
        return;
    }
    g_countdownPaused = false;
    SyncCountdownTimer();
}

void PauseCountdownForSettings() {
    if (g_countdownSettingsPaused) {
        return;
    }
    g_countdownSettingsPaused = true;
    SyncCountdownTimer();
}

void ResumeCountdownForSettings() {
    if (!g_countdownSettingsPaused) {
        return;
    }
    g_countdownSettingsPaused = false;
    SyncCountdownTimer();
}

bool IsCountdownRunning() {
    return g_countDownWindow && IsWindow(g_countDownWindow) &&
           IsWindowVisible(g_countDownWindow) && !g_countdownPaused &&
           !g_countdownSettingsPaused;
}

const wchar_t* TaskAsset(TaskType task) {
    switch (task) {
    case TaskType::English: return kEnglishHtml;
    case TaskType::Mcq: return kMcqHtml;
    case TaskType::Japanese: return kJapaneseHtml;
    case TaskType::Dumbbell: return kDumbbellHtml;
    case TaskType::Alphabet: return kAlphabetHtml;
    case TaskType::Squat: return kSquatHtml;
    }
    return kEnglishHtml;
}

void NavigateMainToTask(TaskType task) {
    g_currentTask = task;
    if (!g_mainViewController) return;
    ComPtr<ICoreWebView2> webView;
    if (FAILED(g_mainViewController->get_CoreWebView2(&webView)) || !webView) return;
    const std::wstring url = AppAssetUrl(TaskAsset(task));

    // Hide the old page until NavigationCompleted shows the next one. A failed
    // Navigate must not restore the previous task's document.
    g_mainViewController->put_IsVisible(FALSE);
    if (FAILED(webView->Navigate(url.c_str()))) return;
}

}  // namespace wordlock
