#pragma once

#include <windows.h>

namespace pomodorolockcpp {

// Window messages shared by the application and the end-to-end tests.
constexpr UINT kTrayMessage = WM_APP + 1;
constexpr UINT kTestQuitMessage = WM_APP + 2;
constexpr UINT kThemeChangedMessage = WM_APP + 3;
constexpr UINT kTestPauseCountdownMessage = WM_APP + 4;
constexpr UINT kTestResumeCountdownMessage = WM_APP + 5;
constexpr UINT kTestOpenSettingsMessage = WM_APP + 6;
constexpr UINT kRelaunchQuitMessage = WM_APP + 0x50;

}  // namespace pomodorolockcpp
