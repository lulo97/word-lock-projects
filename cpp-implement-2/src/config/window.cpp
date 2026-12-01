#include "config.h"

namespace pomodorolockcpp {

// Resource and window identity.
const int IDI_APP_ICON = 1;
const int kClientWidth = 1280;
const int kClientHeight = 720;
const wchar_t kWindowClass[] = L"MainWindow";
const wchar_t kCountDownClass[] = L"CountDownWindow";
const wchar_t kSettingClass[] = L"SettingWindows";
const wchar_t kIgnoreClass[] = L"IgnoreWordsWindows";
const wchar_t kTaskLogClass[] = L"TaskLogWindows";
const wchar_t kEnglishWordLogClass[] = L"EnglishWordLogWindows";
const wchar_t kWindowTitle[] = L"MainWindow";
const wchar_t kCountDownTitle[] = L"CountDownWindow";
const wchar_t kSettingTitle[] = L"SettingWindows";
const wchar_t kIgnoreTitle[] = L"IgnoreWordsWindows";
const wchar_t kTaskLogTitle[] = L"Task log";
const wchar_t kEnglishWordLogTitle[] = L"English word log today";

// Tray UI.
const wchar_t kTrayTip[] = L"PomodoroLockCpp";
const wchar_t kErrorDialogTitle[] = L"Error";
const wchar_t kTrayIconFailureMessage[] = L"Failed to add the tray icon.";
const wchar_t kCreateWindowFailureMessage[] = L"CreateWindowExW failed.";
const wchar_t kTrayMenuShowApp[] = L"Show App";
const wchar_t kTrayMenuPause[] = L"Pause Countdown";
const wchar_t kTrayMenuResume[] = L"Resume Countdown";
const wchar_t kTrayMenuSettings[] = L"Settings";
const wchar_t kTrayMenuTaskLog[] = L"Task log";
const wchar_t kTrayMenuEnglishWordLog[] = L"English word log today";
const wchar_t kTrayMenuQuit[] = L"Quit";
const int kTrayIconSize = 16;
const UINT kTrayIconId = 1;
const UINT_PTR kCountDownTimerId = 1;
const UINT_PTR kChromeFreezeTimerId = 2;

// Countdown overlay layout.
const int kCountDownWidth = 100;
const int kCountDownHeight = 50;
const int kCountDownMargin = 10;
const BYTE kCountDownOpacity = 128;
const int kCountDownFontHeight = 28;

// Settings and ignore-window sizes.
const int kSettingWindowWidth = 780;
const int kSettingWindowHeight = 780;
const int kIgnoreWindowWidth = 560;
const int kIgnoreWindowHeight = 620;
const int kTaskLogWindowWidth = 900;
const int kTaskLogWindowHeight = 720;
const int kEnglishWordLogWindowWidth = 720;
const int kEnglishWordLogWindowHeight = 560;

}  // namespace pomodorolockcpp
