#include "app.h"

namespace pomodorolockcpp {

namespace {

HWND CreateEnglishWordLogWindow() {
    const UINT dpi = SystemDpi();
    const std::wstring className = WindowClassForCurrentProcess(kEnglishWordLogClass);
    return CreateWindowExW(
        0,
        className.c_str(),
        kEnglishWordLogTitle,
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT,
        ScaleForDpi(kEnglishWordLogWindowWidth, dpi),
        ScaleForDpi(kEnglishWordLogWindowHeight, dpi),
        g_mainWindow,
        nullptr,
        g_hInstance,
        nullptr);
}

void RefreshEnglishWordLogView() {
    if (!g_englishWordLogController) {
        return;
    }
    ComPtr<ICoreWebView2> webView;
    if (SUCCEEDED(g_englishWordLogController->get_CoreWebView2(&webView)) && webView) {
        webView->PostWebMessageAsJson(L"{\"type\":\"english-word-log:refresh\"}");
    }
}

}  // namespace

void OpenEnglishWordLogWindow() {
    PauseCountdownForWindow(CountdownPauseSource::EnglishWordLog);
    const bool existed = g_englishWordLogWindow && IsWindow(g_englishWordLogWindow);
    if (!existed) {
        g_englishWordLogWindow = CreateEnglishWordLogWindow();
    }
    if (!g_englishWordLogWindow) {
        ResumeCountdownForWindow(CountdownPauseSource::EnglishWordLog);
        return;
    }
    ShowWindow(g_englishWordLogWindow, SW_SHOW);
    SetForegroundWindow(g_englishWordLogWindow);
    if (existed) {
        RefreshEnglishWordLogView();
    }
}

void HideEnglishWordLogWindow() {
    if (g_englishWordLogWindow && IsWindow(g_englishWordLogWindow)) {
        ShowWindow(g_englishWordLogWindow, SW_HIDE);
    }
    ResumeCountdownForWindow(CountdownPauseSource::EnglishWordLog);
}

LRESULT CALLBACK EnglishWordLogWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE:
        InitializeWebView(hwnd, kEnglishWordLogHtml, &g_englishWordLogController);
        return 0;

    case WM_ERASEBKGND:
        PaintThemedWindowBackground(hwnd, reinterpret_cast<HDC>(wParam));
        return TRUE;

    case WM_DPICHANGED:
        HandleDpiChanged(hwnd, lParam);
        return 0;

    case WM_SIZE:
        UpdateWebViewBounds(hwnd, g_englishWordLogController);
        break;

    case WM_CLOSE:
        HideEnglishWordLogWindow();
        return 0;

    case WM_DESTROY:
        ResumeCountdownForWindow(CountdownPauseSource::EnglishWordLog);
        UnregisterWebViewBinding(g_englishWordLogController.Get());
        g_englishWordLogController.Reset();
        g_englishWordLogWindow = nullptr;
        return 0;

    default:
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }

    return DefWindowProcW(hwnd, message, wParam, lParam);
}

}  // namespace pomodorolockcpp
