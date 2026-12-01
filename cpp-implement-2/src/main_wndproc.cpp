#include "app.h"

namespace pomodorolockcpp {

LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE:
        g_mainWindow = hwnd;
        g_trayIcon.cbSize = sizeof(g_trayIcon); g_trayIcon.hWnd = hwnd;
        g_trayIcon.uID = kTrayIconId; g_trayIcon.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
        g_trayIcon.uCallbackMessage = kTrayMessage; g_trayIcon.hIcon = LoadAppIcon(kTrayIconSize, kTrayIconSize);
        wcscpy_s(g_trayIcon.szTip, kTrayTip);

        if (!Shell_NotifyIconW(NIM_ADD, &g_trayIcon))
            MessageBoxW(hwnd, kTrayIconFailureMessage, kErrorDialogTitle, MB_ICONERROR | MB_OK);
        return 0;

    case kTrayMessage:
        switch (static_cast<UINT>(lParam)) {
        case WM_RBUTTONUP:
            ShowTrayMenu(hwnd);
            return 0;
        case WM_LBUTTONUP:
            ToggleMainWindow();
            return 0;
        default:
            return 0;
        }

    case kRelaunchQuitMessage:
        QuitApp();
        return 0;

    case kTestQuitMessage:
    case kTestOpenSettingsMessage:
        if (IsTestModeEnabled()) {
            if (message == kTestQuitMessage) QuitApp(); else OpenSettingWindow();
            return 0;
        }
        break;

    case WM_SIZE:
        // Minimize goes to the tray; use the tray icon or menu to bring it back.
        if (wParam == SIZE_MINIMIZED) {
            ShowWindow(hwnd, SW_HIDE);
            SyncChromeFreeze();
            return 0;
        }
        UpdateWebViewBounds(hwnd, g_mainViewController);
        break;

    case WM_DPICHANGED:
        HandleDpiChanged(hwnd, lParam);
        return 0;

    case WM_ERASEBKGND:
        PaintThemedWindowBackground(hwnd, reinterpret_cast<HDC>(wParam));
        return TRUE;

    case WM_TIMER:
        if (wParam == kChromeFreezeTimerId && g_settings.chromeFreeze && IsWindowVisible(hwnd))
            FreezeChromeProcesses();
        return 0;

    case WM_CLOSE:
        if (g_isQuitting) {
            QuitApp();
        } else {
            FinishCurrentTask();
        }
        return 0;

    case WM_DESTROY:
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
        g_mainWindow = nullptr; g_countDownWindow = nullptr; g_ignoreWordsWindow = nullptr;
        PostQuitMessage(0);
        return 0;

    default:
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
    return 0;
}

}  // namespace pomodorolockcpp
