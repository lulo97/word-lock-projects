#include "app.h"

namespace pomodorolockcpp {

namespace {

HWND CreateTaskLogWindow() {
    const UINT dpi = SystemDpi();
    const std::wstring className = WindowClassForCurrentProcess(kTaskLogClass);
    return CreateWindowExW(
        0,
        className.c_str(),
        kTaskLogTitle,
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT,
        ScaleForDpi(kTaskLogWindowWidth, dpi),
        ScaleForDpi(kTaskLogWindowHeight, dpi),
        g_mainWindow,
        nullptr,
        g_hInstance,
        nullptr);
}

void RefreshTaskLogView() {
    if (!g_taskLogController) {
        return;
    }
    ComPtr<ICoreWebView2> webView;
    if (SUCCEEDED(g_taskLogController->get_CoreWebView2(&webView)) && webView) {
        webView->PostWebMessageAsJson(L"{\"type\":\"task-log:refresh\"}");
    }
}

}  // namespace

void OpenTaskLogWindow() {
    AppendTestMessageLog(L"test:task-log-open-requested");
    // Stop the countdown exactly like opening Settings does: the countdown
    // window stays visible, but its timer waits until the task log closes.
    PauseCountdownForWindow(CountdownPauseSource::TaskLog);
    const bool existed = g_taskLogWindow && IsWindow(g_taskLogWindow);
    if (!existed) {
        g_taskLogWindow = CreateTaskLogWindow();
    }
    if (!g_taskLogWindow) {
        ResumeCountdownForWindow(CountdownPauseSource::TaskLog);
        return;
    }
    ShowWindow(g_taskLogWindow, SW_SHOW);
    SetForegroundWindow(g_taskLogWindow);
    if (existed) {
        RefreshTaskLogView();
    }
}

void HideTaskLogWindow() {
    if (g_taskLogWindow && IsWindow(g_taskLogWindow)) {
        ShowWindow(g_taskLogWindow, SW_HIDE);
    }
    ResumeCountdownForWindow(CountdownPauseSource::TaskLog);
}

LRESULT CALLBACK TaskLogWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE:
        InitializeWebView(hwnd, kTaskLogHtml, &g_taskLogController);
        return 0;

    case WM_ERASEBKGND:
        PaintThemedWindowBackground(hwnd, reinterpret_cast<HDC>(wParam));
        return TRUE;

    case WM_DPICHANGED:
        HandleDpiChanged(hwnd, lParam);
        return 0;

    case WM_SIZE:
        UpdateWebViewBounds(hwnd, g_taskLogController);
        break;

    case WM_CLOSE:
        HideTaskLogWindow();
        return 0;

    case WM_DESTROY:
        ResumeCountdownForWindow(CountdownPauseSource::TaskLog);
        UnregisterWebViewBinding(g_taskLogController.Get());
        g_taskLogController.Reset();
        g_taskLogWindow = nullptr;
        return 0;

    default:
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }

    return DefWindowProcW(hwnd, message, wParam, lParam);
}

}  // namespace pomodorolockcpp
