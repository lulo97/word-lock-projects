#include "app.h"

namespace pomodorolockcpp {

void ApplySettingsFromJson(const std::wstring& values, bool confirm) {
    const std::wstring previousDevice = EffectiveYoloDevice();
    double number = 0.0;
    g_settings.tasks.englishWord =
        TryGetBoolField(values, L"englishWord", g_settings.tasks.englishWord);
    g_settings.tasks.multipleChoice =
        TryGetBoolField(values, L"multipleChoice", g_settings.tasks.multipleChoice);
    g_settings.tasks.japaneseWord =
        TryGetBoolField(values, L"japaneseWord", g_settings.tasks.japaneseWord);
    g_settings.tasks.dumbbellWorkout =
        TryGetBoolField(values, L"dumbbellWorkout", g_settings.tasks.dumbbellWorkout);
    g_settings.tasks.japaneseAlphabet =
        TryGetBoolField(values, L"japaneseAlphabet", g_settings.tasks.japaneseAlphabet);
    g_settings.tasks.squatWorkout =
        TryGetBoolField(values, L"squatWorkout", g_settings.tasks.squatWorkout);
    if (TryGetNumberField(values, L"countdownSeconds", number)) {
        g_settings.countdownSeconds = NormalizeCountdownSeconds(number);
    }
    if (TryGetNumberField(values, L"masterVolume", number)) {
        g_settings.masterVolume = NormalizeVolume(number);
    }
    g_settings.chromeFreeze = TryGetBoolField(values, L"chromeFreeze", g_settings.chromeFreeze);
    g_settings.autoStart = TryGetBoolField(values, L"autoStart", g_settings.autoStart);
    g_settings.autoTheme = TryGetBoolField(values, L"autoTheme", g_settings.autoTheme);

    std::wstring theme;
    if (TryGetStringField(values, L"theme", theme)) {
        g_settings.theme = NormalizeTheme(theme);
    }

    std::wstring yoloDevice;
    if (TryGetStringField(values, L"yoloDevice", yoloDevice)) {
        g_settings.yoloDevice =
            NormalizeYoloDeviceForCapabilities(yoloDevice, GetDeviceCapabilities());
    }

    g_nextTaskIndex = 0;
    SaveSettings();
    SyncChromeFreeze();
    ApplyAutoStartPreference(g_settings.autoStart);
    BroadcastTheme(g_settings.theme);

    // WebView2 adapter flags are only read when its environment starts.
    const bool deviceChanged =
        confirm && !IsTestModeEnabled() && !IsChromeFreezeMockEnabled() &&
        EffectiveYoloDevice() != previousDevice;
    if (deviceChanged) {
        HWND parent = g_settingWindow && IsWindow(g_settingWindow) ? g_settingWindow
                                                                   : g_mainWindow;
        const int answer = MessageBoxW(
            parent,
            L"The inference device changed. The app must restart to apply it.\n\n"
            L"Restart now?",
            L"Restart required", MB_YESNO | MB_ICONQUESTION);
        if (answer == IDYES && RelaunchApp()) {
            PostMessageW(g_mainWindow, kRelaunchQuitMessage, 0, 0);
            return;  // don't start the countdown in the dying instance
        }
        // No, or relaunch failed: the setting is saved for the next launch.
    }

    if (confirm) {
        StartCountdown();
    }
}

void SendSettingsToSettingsWebView() {
    if (!g_webViewController) {
        return;
    }
    ComPtr<ICoreWebView2> webView;
    if (SUCCEEDED(g_webViewController->get_CoreWebView2(&webView)) && webView) {
        const std::wstring json =
            L"{\"type\":\"settings:changed\",\"settings\":" + BuildSettingsDataJson() + L"}";
        webView->PostWebMessageAsJson(json.c_str());
    }
}

}  // namespace pomodorolockcpp
