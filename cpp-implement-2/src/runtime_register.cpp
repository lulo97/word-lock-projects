#include "app.h"

namespace pomodorolockcpp {

bool RegisterWindowClass(HINSTANCE hInstance, const wchar_t* className,
                         WNDPROC procedure, const wchar_t* errorText) {
    WNDCLASSW windowClass{};
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = procedure;
    windowClass.hInstance = hInstance;
    windowClass.hIcon = LoadAppIcon();
    windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(GetStockObject(WHITE_BRUSH));
    windowClass.lpszClassName = className;
    if (!RegisterClassW(&windowClass)) {
        MessageBoxW(nullptr, errorText, kErrorDialogTitle, MB_ICONERROR | MB_OK);
        return false;
    }
    return true;
}

bool RegisterAllWindowClasses(HINSTANCE hInstance, const WindowClasses& classes) {
    if (!RegisterWindowClass(hInstance, classes.main.c_str(), WndProc,
                             kRegisterClassMainError)) {
        return false;
    }
    if (!RegisterWindowClass(hInstance, classes.countDown.c_str(), CountDownWndProc,
                             kRegisterClassCountDownError)) {
        return false;
    }
    if (!RegisterWindowClass(hInstance, classes.setting.c_str(), SettingWndProc,
                             kRegisterClassSettingError)) {
        return false;
    }
    if (!RegisterWindowClass(hInstance, classes.ignore.c_str(), IgnoreWordsWndProc,
                             kRegisterClassIgnoreError)) {
        return false;
    }
    if (!RegisterWindowClass(hInstance, classes.taskLog.c_str(), TaskLogWndProc,
                             kRegisterClassTaskLogError)) {
        return false;
    }
    return RegisterWindowClass(hInstance, classes.englishWordLog.c_str(),
                               EnglishWordLogWndProc, kRegisterClassEnglishWordLogError);
}

}  // namespace pomodorolockcpp
