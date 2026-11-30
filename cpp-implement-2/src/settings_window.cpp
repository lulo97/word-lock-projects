#include "app.h"

namespace pomodorolockcpp {

namespace {

HWND CreateSettingWindow() {
    UINT dpi = GetDpiForSystem();
    if (dpi == 0) {
        dpi = USER_DEFAULT_SCREEN_DPI;
    }

    const std::wstring settingClass = WindowClassForCurrentProcess(kSettingClass);
    return CreateWindowExW(
        0,
        settingClass.c_str(),
        kSettingTitle,
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT,
        ScaleForDpi(kSettingWindowWidth, dpi),
        ScaleForDpi(kSettingWindowHeight, dpi),
        g_mainWindow,
        nullptr,
        g_hInstance,
        nullptr);
}

}  // namespace

void PrecreateSettingsWindow() {
    // Build the native window and its WebView controller at startup, while the
    // window stays hidden. Opening Settings then only has to make it visible;
    // it no longer pays the controller-creation cost on the first click.
    if (g_settingWindow && IsWindow(g_settingWindow)) {
        return;
    }
    g_settingWindow = CreateSettingWindow();
}

void OpenSettingWindow() {
    // Keep the countdown window visible, but stop its timer while settings are
    // open. This is independent of a tray pause and of other paused windows.
    PauseCountdownForWindow(CountdownPauseSource::Settings);
    AppendTestMessageLog(L"test:settings-open-requested");
    g_settingsOpenRequested = true;
    if (!g_settingWindow || !IsWindow(g_settingWindow)) {
        g_settingWindow = CreateSettingWindow();
    }

    if (g_settingWindow) {
        RequestSettingsNavigation();
        SendSettingsToSettingsWebView();
        ShowWindow(g_settingWindow, SW_SHOW);
        SetForegroundWindow(g_settingWindow);
    } else {
        ResumeCountdownForWindow(CountdownPauseSource::Settings);
    }
}

LRESULT CALLBACK SettingWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE:
        InitializeSettingsWebView(hwnd);
        return 0;

    case WM_ERASEBKGND:
        PaintThemedWindowBackground(hwnd, reinterpret_cast<HDC>(wParam));
        return TRUE;

    case WM_DPICHANGED:
        HandleDpiChanged(hwnd, lParam);
        return 0;

    case WM_SIZE:
        UpdateWebViewBounds(hwnd, g_webViewController);
        break;

    case WM_CLOSE:
        // Closing without confirming reverts a live theme preview.
        BroadcastTheme(g_settings.theme);
        HideSettingsWindows();
        return 0;

    case WM_DESTROY:
        UnregisterWebViewBinding(g_webViewController.Get());
        g_webViewController.Reset();
        g_settingWindow = nullptr;
        return 0;

    default:
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }

    return DefWindowProcW(hwnd, message, wParam, lParam);
}

}  // namespace pomodorolockcpp
