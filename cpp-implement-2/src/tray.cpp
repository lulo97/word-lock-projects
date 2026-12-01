#include "app.h"

namespace pomodorolockcpp {

void ShowTrayMenu(HWND hwnd) {
    POINT cursor{};
    GetCursorPos(&cursor);

    HMENU menu = CreatePopupMenu();
    if (!menu) {
        return;
    }

    // Keyboard selection of a popup menu requires the menu owner to be
    // foreground. Attach to the current foreground input thread so
    // SetForegroundWindow is accepted even when another process owns focus.
    const HWND foreground = GetForegroundWindow();
    const DWORD foregroundThread = GetWindowThreadProcessId(foreground, nullptr);
    const DWORD currentThread = GetCurrentThreadId();
    const bool attached = foregroundThread != 0 && foregroundThread != currentThread &&
                          AttachThreadInput(currentThread, foregroundThread, TRUE);
    SetForegroundWindow(hwnd);

    AppendMenuW(menu, MF_STRING, ID_TRAY_OPEN, kTrayMenuShowApp);

    const bool countdownVisible = g_countDownWindow && IsWindow(g_countDownWindow) &&
                              IsWindowVisible(g_countDownWindow);
    AppendMenuW(menu,
                MF_STRING | (countdownVisible ? MF_ENABLED : MF_GRAYED),
                ID_TRAY_COUNTDOWN,
                g_countdownPaused ? kTrayMenuResume : kTrayMenuPause);

    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    if (IsTestModeEnabled()) {
        // Keep the last two items unchanged for the existing Settings tray
        // test, which reaches them with End/Up instead of screen geometry.
        AppendMenuW(menu, MF_STRING, ID_TRAY_TASK_LOG, kTrayMenuTaskLog);
        AppendMenuW(menu, MF_STRING, ID_TRAY_EXIT, kTrayMenuQuit);
        AppendMenuW(menu, MF_STRING, ID_TRAY_SETTING, kTrayMenuSettings);
    } else {
        AppendMenuW(menu, MF_STRING, ID_TRAY_SETTING, kTrayMenuSettings);
        AppendMenuW(menu, MF_STRING, ID_TRAY_TASK_LOG, kTrayMenuTaskLog);
        AppendMenuW(menu, MF_STRING, ID_TRAY_ENGLISH_WORD_LOG, kTrayMenuEnglishWordLog);
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_STRING, ID_TRAY_EXIT, kTrayMenuQuit);
    }

    UINT command = TrackPopupMenu(
        menu,
        TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_LEFTALIGN,
        cursor.x, cursor.y,
        0,
        hwnd,
        nullptr);

    if (attached) {
        AttachThreadInput(currentThread, foregroundThread, FALSE);
    }
    DestroyMenu(menu);
    PostMessageW(hwnd, WM_NULL, 0, 0);

    switch (command) {
    case ID_TRAY_OPEN:
        ShowMainWindow();
        break;
    case ID_TRAY_COUNTDOWN:
        if (g_countdownPaused) {
            ResumeCountdown();
        } else {
            PauseCountdown();
        }
        break;
    case ID_TRAY_SETTING:
        OpenSettingWindow();
        break;
    case ID_TRAY_TASK_LOG:
        OpenTaskLogWindow();
        break;
    case ID_TRAY_ENGLISH_WORD_LOG:
        OpenEnglishWordLogWindow();
        break;
    case ID_TRAY_EXIT:
        // Distinguish an intentional quit from closing the task window, which
        // only returns to the countdown.
        QuitApp();
        break;
    default:
        break;
    }
}

}  // namespace pomodorolockcpp
