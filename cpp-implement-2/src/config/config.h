#pragma once

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <string>

namespace pomodorolockcpp {

struct ThemePalette {
    COLORREF background;
    COLORREF text;
    const wchar_t* font;
    bool bold;
};

struct ThemeConfig {
    const wchar_t* id;
    const wchar_t* name;
    const wchar_t* description;
    ThemePalette palette;
};

extern const ThemeConfig kThemes[];
extern const std::size_t kThemeCount;

// Compile-time menu command IDs (used in switch labels).
enum : UINT {
    ID_TRAY_OPEN = 1,
    ID_TRAY_SETTING = 2,
    ID_TRAY_EXIT = 3,
    ID_TRAY_COUNTDOWN = 4,
    ID_TRAY_TASK_LOG = 5,
    ID_TRAY_ENGLISH_WORD_LOG = 6,
};

// Resource, window, tray, and layout.
extern const int IDI_APP_ICON;
extern const int kClientWidth;
extern const int kClientHeight;
extern const wchar_t kWindowClass[];
extern const wchar_t kCountDownClass[];
extern const wchar_t kSettingClass[];
extern const wchar_t kIgnoreClass[];
extern const wchar_t kTaskLogClass[];
extern const wchar_t kEnglishWordLogClass[];
extern const wchar_t kWindowTitle[];
extern const wchar_t kCountDownTitle[];
extern const wchar_t kSettingTitle[];
extern const wchar_t kIgnoreTitle[];
extern const wchar_t kTaskLogTitle[];
extern const wchar_t kEnglishWordLogTitle[];
extern const wchar_t kTrayTip[];
extern const wchar_t kErrorDialogTitle[];
extern const wchar_t kTrayIconFailureMessage[];
extern const wchar_t kCreateWindowFailureMessage[];
extern const wchar_t kTrayMenuShowApp[];
extern const wchar_t kTrayMenuPause[];
extern const wchar_t kTrayMenuResume[];
extern const wchar_t kTrayMenuSettings[];
extern const wchar_t kTrayMenuTaskLog[];
extern const wchar_t kTrayMenuEnglishWordLog[];
extern const wchar_t kTrayMenuQuit[];
extern const int kTrayIconSize;
extern const UINT kTrayIconId;
extern const UINT_PTR kCountDownTimerId;
extern const UINT_PTR kChromeFreezeTimerId;
extern const int kCountDownWidth;
extern const int kCountDownHeight;
extern const int kCountDownMargin;
extern const BYTE kCountDownOpacity;
extern const int kCountDownFontHeight;
extern const int kSettingWindowWidth;
extern const int kSettingWindowHeight;
extern const int kIgnoreWindowWidth;
extern const int kIgnoreWindowHeight;
extern const int kTaskLogWindowWidth;
extern const int kTaskLogWindowHeight;
extern const int kEnglishWordLogWindowWidth;
extern const int kEnglishWordLogWindowHeight;

// Countdown, timers, and normalization limits.
extern const int kCountDownStartSeconds;
extern const int kCountdownMinSeconds;
extern const int kCountdownMaxSeconds;
extern const int kCountdownTickMs;
extern const int kChromeFreezeIntervalMs;
extern const int kTaskIndexWrap;
extern const int kGpuRefreshIntervalMs;
extern const int kExitFallbackMs;
extern const int kLoadingSafetyMs;
extern const int kRelaunchWaitMs;
extern const int kRelaunchChildrenSettleMs;
extern const int kWorkoutTargetReps;
extern const int kTaskLogDays;
extern const int kDefaultSelectionRangeDays;
extern const double kCaloriePerRep;
extern const double kBytesPerMb;
extern const double kPi;
extern const double kVolumeStep;
extern const double kVolumeMin;
extern const double kVolumeMax;
extern const int kHttpOkStatus;
extern const wchar_t kHttpOkReason[];
extern const int kHttpForbiddenStatus;
extern const wchar_t kHttpForbiddenReason[];
extern const int kHttpSuccessMin;
extern const int kHttpSuccessEnd;
extern const BYTE kOpaqueAlpha;

// Registry/autostart.
extern const std::size_t kRegistryBinaryBufferBytes;
extern const std::size_t kRegistryStringBufferChars;
extern const BYTE kStartupApprovedEnabledFlag;
extern const wchar_t kStartupApprovedRunKey[];
extern const wchar_t kLegacyRunValue[];
extern const wchar_t kRunKey[];
extern const wchar_t kRunValue[];
extern const wchar_t kRelaunchArg[];
extern const wchar_t kProcessorRegistryKey[];
extern const wchar_t kProcessorNameValue[];
constexpr std::size_t kProcessorNameBufferChars = 256;
extern const wchar_t* const kEnvFalseValues[];
extern const std::size_t kEnvFalseValueCount;
extern const wchar_t* const kEnvTrueValues[];
extern const std::size_t kEnvTrueValueCount;

// WAV/PCM format constants.
extern const int kPcmFormatTag;
extern const int kPcmBitsPerSample;
extern const std::size_t kWavHeaderBytes;
extern const std::size_t kWavFmtChunkBytes;
extern const std::size_t kWavDataStep;
extern const int kInt16Min;
extern const int kInt16Max;
extern const char kOggSignature[];
extern const char kWavRiffSignature[];
extern const char kWaveSignature[];

// Process, environment, and test switches.
extern const wchar_t kSingleInstanceMutexName[];
extern const wchar_t kChromeProcessName[];
extern const wchar_t kChromeFreezeMockEnv[];
extern const wchar_t kTestChromeFreezeEnv[];
extern const wchar_t kTestCountdownSecondsEnv[];
extern const wchar_t kTestAutoThemeEnv[];
extern const wchar_t kTestFreezeIntervalMsEnv[];
extern const wchar_t kTestCountdownTickMsEnv[];
extern const wchar_t kTestSingleInstanceEnv[];
extern const wchar_t kTestSingleInstanceNameEnv[];
extern const wchar_t kUseTestDataEnv[];
extern const wchar_t kTestModeEnv[];
extern const wchar_t kTestHomeEnv[];
extern const wchar_t kTestDomDumpFileEnv[];
extern const wchar_t kDumbbellMockEnv[];
extern const wchar_t kSquatMockEnv[];
extern const wchar_t kAlphabetAutoDoneEnv[];
extern const wchar_t kTestCommandFileEnv[];
extern const wchar_t kTestIgnoreCommandFileEnv[];
extern const wchar_t kTestMessageLogFileEnv[];
extern const wchar_t kDumbbellVideoEnv[];
extern const wchar_t kCpuLerpEmaReferenceOutEnv[];
extern const wchar_t kTestYoloDeviceEnv[];
extern const wchar_t kTestOpenSettingsArg[];
extern const wchar_t kTestOpenTaskLogArg[];
extern const wchar_t kTestOpenDumbbellArg[];
extern const wchar_t kTestOpenSquatArg[];
extern const wchar_t kTestOpenEnglishArg[];
extern const wchar_t kTestOpenJapaneseArg[];
extern const wchar_t kTestOpenAlphabetArg[];
extern const wchar_t kTestIgpuAvailableEnv[];
extern const wchar_t kTestGpuAvailableEnv[];
extern const wchar_t kTestGpuNameEnv[];
extern const wchar_t kEnvFlagEnabledValue[];
extern const wchar_t kTestClassSuffix[];
extern const wchar_t kNameSeparator[];
extern const wchar_t kPortableExecutableEnv[];
extern const wchar_t kUserProfileEnv[];
extern const wchar_t kDataDirectoryName[];
extern const wchar_t kRegisterClassMainError[];
extern const wchar_t kRegisterClassCountDownError[];
extern const wchar_t kRegisterClassSettingError[];
extern const wchar_t kRegisterClassIgnoreError[];
extern const wchar_t kRegisterClassTaskLogError[];
extern const wchar_t kRegisterClassEnglishWordLogError[];
extern const wchar_t kCreateCountDownWindowError[];
extern const wchar_t kWebViewEnvironmentErrorMessage[];
extern const wchar_t kWebViewControllerErrorMessage[];
std::wstring BrowserArgumentsForDevice(const std::wstring& device);
extern const wchar_t kVirtualHostName[];
extern const bool kKillMainWebViewOnTaskFinish;
// Set to false to restore the original round-robin task rotation.
extern const bool kUseRandomTaskSelection;

// Settings and asset file names.
extern const wchar_t kSettingsJsonFile[];
extern const wchar_t kDatabaseFile[];
extern const char kInMemoryDatabase[];
extern const wchar_t kSettingsHtml[];
extern const wchar_t kIgnoreWordsHtml[];
extern const wchar_t kTaskLogHtml[];
extern const wchar_t kEnglishWordLogHtml[];
extern const wchar_t kDumbbellHtml[];
extern const wchar_t kSquatHtml[];
extern const wchar_t kAlphabetHtml[];
extern const wchar_t kEnglishHtml[];
extern const wchar_t kJapaneseHtml[];
extern const wchar_t kMcqHtml[];
extern const wchar_t kInfoPageSuffix[];
extern const wchar_t kResultPageSuffix[];
extern const wchar_t kAppUriPrefix[];
extern const std::size_t kAppUriPrefixLength;
extern const wchar_t kAppResourceFilter[];

// TTS.
extern const wchar_t kTtsHost[];
extern const unsigned short kTtsPort;
extern const wchar_t kTtsPath[];
extern const wchar_t kTtsUnavailableMessage[];
extern const wchar_t kTtsMockEnv[];
extern const char kTtsVoice[];
extern const std::int64_t kTtsCacheMaxBytes;
extern const wchar_t kTtsMockFailValue[];
extern const wchar_t kTtsUserAgent[];
extern const wchar_t kTtsHttpPostMethod[];
extern const wchar_t kTtsContentTypeHeader[];
extern const DWORD kTtsHttpResolveTimeoutMs;
extern const DWORD kTtsHttpDataTimeoutMs;
extern const std::size_t kTtsReadChunkBytes;
extern const wchar_t kFfmpegExecutable[];
extern const wchar_t kTtsTempStemPrefix[];
extern const wchar_t kFfmpegQuietOverwritePrefix[];
extern const wchar_t kFfmpegOggOptions[];
extern const wchar_t kFfmpegWavOptions[];
extern const int kMockTtsSampleRate;
extern const int kMockTtsSampleCount;
extern const double kMockTtsToneHz;
extern const double kMockTtsAmplitude;

// GPU/tooling integration strings.
extern const wchar_t kNvidiaSmiQueryCommand[];
extern const wchar_t kNvidiaSmiUsedCommand[];
extern const wchar_t kNvidiaSmiGpuUsedCommand[];
extern const wchar_t kNvidiaSmiProcessTableCommand[];
extern const wchar_t kGpuNameQueryCommand[];
extern const wchar_t kVramCounterPath[];
extern const wchar_t kVramPidPattern[];
extern const char kNvidiaSmiWebViewToken[];
extern const char kNvidiaSmiAppToken[];
extern const char kNvidiaSmiMiBToken[];

// JavaScript-facing configuration, injected by BuildBootScript(). All values
// consumed by WebView scripts are defined in src/config/webview_config*.cpp.
std::wstring BuildWebViewConfigJson();

// User-facing defaults.
extern const wchar_t kDefaultThemeId[];
extern const wchar_t kIgnoreError[];
extern const bool kDefaultEnglishTask;
extern const bool kDefaultMcqTask;
extern const bool kDefaultJapaneseTask;
extern const bool kDefaultDumbbellTask;
extern const bool kDefaultSquatTask;
extern const bool kDefaultAlphabetTask;
extern const double kDefaultMasterVolume;
extern const bool kDefaultChromeFreeze;
extern const bool kDefaultAutoStart;
extern const bool kDefaultAutoTheme;
extern const wchar_t kDefaultYoloDevice[];

}  // namespace pomodorolockcpp
