#include "config.h"

#include <iterator>

namespace pomodorolockcpp {

// Chrome freeze feature switches.
const wchar_t kChromeFreezeMockEnv[] = L"POMODOROLOCKCPP_CHROME_FREEZE_MOCK";
const wchar_t kTestChromeFreezeEnv[] = L"POMODOROLOCKCPP_TEST_CHROME_FREEZE";
const wchar_t kTestFreezeIntervalMsEnv[] = L"POMODOROLOCKCPP_TEST_FREEZE_INTERVAL_MS";

// Countdown switches.
const wchar_t kTestCountdownSecondsEnv[] = L"POMODOROLOCKCPP_TEST_COUNTDOWN_SECONDS";
const wchar_t kTestCountdownTickMsEnv[] = L"POMODOROLOCKCPP_TEST_COUNTDOWN_TICK_MS";

// Theme, data, and test-mode switches.
const wchar_t kTestAutoThemeEnv[] = L"POMODOROLOCKCPP_TEST_AUTO_THEME";
const wchar_t kUseTestDataEnv[] = L"POMODOROLOCKCPP_USE_TEST_DATA";
const wchar_t kTestModeEnv[] = L"POMODOROLOCKCPP_TEST_MODE";
const wchar_t kTestHomeEnv[] = L"POMODOROLOCKCPP_TEST_HOME";
const wchar_t kDumbbellMockEnv[] = L"POMODOROLOCKCPP_DUMBBELL_MOCK";
const wchar_t kSquatMockEnv[] = L"POMODOROLOCKCPP_SQUAT_MOCK";
const wchar_t kAlphabetAutoDoneEnv[] = L"POMODOROLOCKCPP_ALPHABET_AUTO_DONE";

// Single-instance switches.
const wchar_t kTestSingleInstanceEnv[] = L"POMODOROLOCKCPP_TEST_SINGLE_INSTANCE";
const wchar_t kTestSingleInstanceNameEnv[] = L"POMODOROLOCKCPP_TEST_SINGLE_INSTANCE_NAME";

// Test hooks and command-line arguments.
const wchar_t kTestDomDumpFileEnv[] = L"POMODOROLOCKCPP_TEST_DOM_DUMP_FILE";
const wchar_t kTestCommandFileEnv[] = L"POMODOROLOCKCPP_TEST_COMMAND_FILE";
const wchar_t kTestIgnoreCommandFileEnv[] = L"POMODOROLOCKCPP_TEST_IGNORE_COMMAND_FILE";
const wchar_t kTestMessageLogFileEnv[] = L"POMODOROLOCKCPP_TEST_MESSAGE_LOG_FILE";
const wchar_t kDumbbellVideoEnv[] = L"POMODOROLOCKCPP_DUMBBELL_VIDEO";
const wchar_t kCpuLerpEmaReferenceOutEnv[] = L"POMODOROLOCKCPP_CPU_LERP_EMA_REFERENCE_OUT";
const wchar_t kTestYoloDeviceEnv[] = L"POMODOROLOCKCPP_TEST_YOLO_DEVICE";
const wchar_t kTestOpenSettingsArg[] = L"--test-open-settings";
const wchar_t kTestOpenTaskLogArg[] = L"--test-open-task-log";
const wchar_t kTestOpenDumbbellArg[] = L"--test-open-dumbbell";
const wchar_t kTestOpenSquatArg[] = L"--test-open-squat";
const wchar_t kTestOpenEnglishArg[] = L"--test-open-english";
const wchar_t kTestOpenJapaneseArg[] = L"--test-open-japanese";
const wchar_t kTestOpenAlphabetArg[] = L"--test-open-alphabet";

// Boolean environment text values.
const wchar_t* const kEnvFalseValues[] = {L"0", L"false", L"no"};
const std::size_t kEnvFalseValueCount = std::size(kEnvFalseValues);
const wchar_t* const kEnvTrueValues[] = {L"1", L"true", L"yes"};
const std::size_t kEnvTrueValueCount = std::size(kEnvTrueValues);

// Command-line switches.
const wchar_t kRelaunchArg[] = L"--relaunch-pid=";

// Feature flag: finished-task WebView behavior.
const bool kKillMainWebViewOnTaskFinish = true;

// Feature flag: random task selection (lowest attempt count, random tie-break).
// Change this one line to false to use the original round-robin rotation.
const bool kUseRandomTaskSelection = true;

}  // namespace pomodorolockcpp
