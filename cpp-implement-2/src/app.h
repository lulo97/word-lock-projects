#pragma once

#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <objbase.h>
#include <tlhelp32.h>
#include <winhttp.h>
#include <wrl.h>
#include <wrl/client.h>
#include <WebView2.h>
#include <WebView2EnvironmentOptions.h>
#include <sqlite3.h>

#include "app_messages.h"
#include "config/config.h"
#include "selection/selection.h"
#include "selection/selection_config.h"
#include "selection/selection_queries.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <cstdint>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace pomodorolockcpp {

using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;

HICON LoadAppIcon(int width = 0, int height = 0);


struct TaskSettings {
    bool englishWord = kDefaultEnglishTask;
    bool multipleChoice = kDefaultMcqTask;
    bool japaneseWord = kDefaultJapaneseTask;
    bool dumbbellWorkout = kDefaultDumbbellTask;
    bool japaneseAlphabet = kDefaultAlphabetTask;
    bool squatWorkout = kDefaultSquatTask;
};

enum class TaskType { English, Mcq, Japanese, Dumbbell, Alphabet, Squat };

struct IgnoreWords {
    std::vector<std::wstring> english;
    std::vector<std::wstring> japanese;
    std::vector<std::wstring> japaneseDrawUnit;
};

struct AppSettings {
    TaskSettings tasks;
    int countdownSeconds = kCountDownStartSeconds;
    double masterVolume = kDefaultMasterVolume;
    bool chromeFreeze = kDefaultChromeFreeze;
    bool autoStart = kDefaultAutoStart;
    bool autoTheme = kDefaultAutoTheme;
    std::wstring theme = kDefaultThemeId;
    std::wstring yoloDevice = kDefaultYoloDevice;  // "cpu", "cpu-lerp-ema", "igpu", or "gpu"
    bool isGPU = false;  // cached dedicated-GPU probe; persisted in settings.json
    std::wstring gpuName;  // short GPU model number, persisted in settings.json
    IgnoreWords ignoreWords;
};

struct NvidiaSmiResult {
    bool available = false;
    std::wstring name;
    double totalMb = 0.0;
    double usedMb = 0.0;
};

struct WorkoutDeviceCapabilities {
    bool igpu = false;
    bool gpu = false;
};

extern AppSettings g_settings;
extern sqlite3* g_db;
extern int g_nextTaskIndex;
extern TaskType g_currentTask;
extern int g_countdownSeconds;
extern bool g_countdownPaused;
enum class CountdownPauseSource { Settings, TaskLog, EnglishWordLog };
extern POINT g_countDownPosition;
extern bool g_countDownPositionValid;

extern std::wstring g_countDownTheme;

struct WebViewBinding {
    ComPtr<ICoreWebView2Controller> controller;
    EventRegistrationToken messageToken{};
    std::wstring bootScriptId;
    bool bootScriptReady = false;
};

extern std::vector<WebViewBinding> g_webViewBindings;
extern std::unordered_map<DWORD, FILETIME> g_heldChromeProcesses;
extern bool g_chromeFreezeShutdownDone;

// Created once during startup and shared by every WebView controller. Creating
// the environment lazily inside each window made the first open of that window
// pay the whole WebView2 runtime initialization cost.
struct WebViewEnvironmentState {
    ComPtr<ICoreWebView2Environment> environment;
    ComPtr<ICoreWebView2Environment2> environment2;
    std::wstring assetFolder;
    bool hasVirtualHostMapping = false;
    bool started = false;
    bool ready = false;
    bool failed = false;
    HRESULT failure = S_OK;
};
extern WebViewEnvironmentState g_webViewEnvironment;

// Held for the lifetime of the winning instance; OS releases it on process exit.
extern HANDLE g_singleInstanceMutex;
extern HINSTANCE g_hInstance;
extern HWND g_mainWindow;
extern HWND g_countDownWindow;
extern HWND g_settingWindow;
extern HWND g_ignoreWordsWindow;
extern HWND g_taskLogWindow;
extern HWND g_englishWordLogWindow;
extern bool g_mainWebViewInitialized;
extern bool g_isQuitting;
extern NOTIFYICONDATAW g_trayIcon;
extern ComPtr<ICoreWebView2Controller> g_mainViewController;
// Holds the controller output for the currently requested main WebView.
extern std::shared_ptr<ComPtr<ICoreWebView2Controller>>
    g_mainWebViewControllerRequest;
extern ComPtr<ICoreWebView2Controller> g_webViewController;
extern ComPtr<ICoreWebView2Controller> g_ignoreWordsController;
extern ComPtr<ICoreWebView2Controller> g_taskLogController;
extern ComPtr<ICoreWebView2Controller> g_englishWordLogController;

LRESULT CALLBACK CountDownWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

using WebViewReady = std::function<void(ComPtr<ICoreWebView2>&)>;

struct PendingWebViewCreate {
    HWND hwnd = nullptr;
    ComPtr<ICoreWebView2Controller>* controllerOut = nullptr;
    WebViewReady onReady;
};
extern std::vector<PendingWebViewCreate> g_pendingWebViewCreates;
extern bool g_settingsOpenRequested;
extern bool g_settingsNavigationStarted;

extern int g_mainWebViewGeneration;

using NtProcessFn = LONG(NTAPI*)(HANDLE);
struct ReplyFn {
    std::function<void(const std::wstring&, const std::wstring&)> fn;
    void operator()(const std::wstring& result,
                    const std::wstring& error = std::wstring()) const {
        fn(result, error);
    }
};

struct WindowClasses {
    std::wstring main;
    std::wstring countDown;
    std::wstring setting;
    std::wstring ignore;
    std::wstring taskLog;
    std::wstring englishWordLog;
};

std::wstring GetExecutableDirectory();
std::wstring AppAssetUrl(const wchar_t* file);
bool IsTestDataMode();
std::wstring GetDataDirectory();
int HexDigit(wchar_t ch);
std::wstring UrlDecode(const std::wstring& value);
bool IsAppResourceUri(const std::wstring& uri);
std::wstring AppRelativePathFromUri(const std::wstring& uri);
std::filesystem::path ResolveAppResourcePath(const std::wstring& relative);
bool IsAppResourceUriAllowed(const std::wstring& uri);
void ShowMainWindow();
void BringWindowToForeground(HWND hwnd);
void NotifyActiveViewHide();
void ToggleMainWindow();
void QuitApp();
bool RelaunchApp();
void WaitForPreviousInstanceIfRelaunched();
void HideSettingsWindows();
void UpdateWebViewBounds(HWND hwnd, ComPtr<ICoreWebView2Controller>& controller);
void DestroyMainWindowResources();
std::wstring GetLaunchExecutablePath();
bool IsAutoStartDisabledByWindows(const std::wstring& valueName);
void RemoveLegacyAutoStartEntry(HKEY key, const std::wstring& launchPath);
void ApplyAutoStartPreference(bool enabled);
void SyncAutoStartOnStartup();
std::wstring Base64Encode(const std::vector<unsigned char>& bytes);
uint32_t ReadLe32(const std::vector<unsigned char>& bytes, size_t offset);
uint16_t ReadLe16(const std::vector<unsigned char>& bytes, size_t offset);
std::wstring BuildBootScript(const std::wstring& theme);
void ResumeAllChromeProcesses();
void FreezeChromeProcesses();
NtProcessFn GetNtProcessFunction(const char* name);
bool SameStartTime(const FILETIME& left, const FILETIME& right);
bool GetProcessStartTime(DWORD processId, FILETIME& startTime);
bool IsChromeProcessId(DWORD processId);
bool ChangeChromeProcessState(DWORD processId, bool suspend);
void UnfreezeHeldChromeProcesses();
void UnfreezeChromeOnExit();
void SyncChromeFreeze();
void StopCountdown();
void StartCountdown();
void PauseCountdown();
void ResumeCountdown();
void SyncCountdownTimer();
void PauseCountdownForWindow(CountdownPauseSource source);
void ResumeCountdownForWindow(CountdownPauseSource source);
void ClearCountdownWindowPauses();
bool IsCountdownPausedForWindow();
bool IsCountdownRunning();   // visible and not paused by the tray or an auxiliary window
void AdvanceTheme();
constexpr UINT_PTR kCloseFallbackTimerId = 0x7F01;
constexpr UINT kCloseFallbackMs = 1000;
void RequestCloseCurrentTask();
void CancelCloseRequest();
bool ConsumeCloseRequest();
void OnCloseFallbackTimer();
void FinishCurrentTask();
void RememberCountDownPosition(HWND hwnd);
void ApplyCountDownPosition(HWND hwnd);
TaskType GetNextTaskType();
const char* TaskCode(TaskType t);
bool ParseTaskCode(const std::wstring& code, TaskType& out);
void EnsureTaskLogTables();
void RecordTaskSession(TaskType t);
bool RecordTaskItem(TaskType t, int refId, const std::string& side, int choice);
std::map<int, int> GetTodaySessionCounts();
std::wstring GetDailyReportJson(int days);
std::wstring GetTodayEnglishWordLogJson();
TaskType PickLeastAttemptedTask(const std::vector<TaskType>& enabled);
const wchar_t* TaskAsset(TaskType task);
void NavigateMainToTask(TaskType task);
LRESULT CALLBACK CountDownWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
bool ExecuteSql(const char* sql);
bool EnsureColumn(const char* table, const char* column, const char* definition);
void InitializeDatabase();
void SeedTestData();
void EnsureJapaneseDrawUnitTable();
void SeedJapaneseDrawUnitData();
std::wstring GetDatabaseInfoJson();
void StartGpuInfoMonitor();
std::wstring GetGpuInfoJson();
bool IsIGPU();
bool IsGPU();
void SetGpuAvailability(bool available);
std::wstring GetGpuName();
void SetGpuName(const std::wstring& name);
std::wstring ExtractGpuNumber(const std::string& text);
const std::vector<std::wstring>& IgpuCpuKeywords();
WorkoutDeviceCapabilities GetDeviceCapabilities();
std::wstring EffectiveYoloDevice();
bool RunHiddenCommand(const std::wstring& cmdLine, std::string& output,
                      DWORD& exitCode);
std::string RunHiddenSmiCommand(const std::wstring& cmdLine);
double QueryNvidiaSmiUsedMb();
NvidiaSmiResult QueryNvidiaSmi();
double QueryProcessTreeVramMb();
int ScaleForDpi(int value, UINT dpi);
void HandleDpiChanged(HWND hwnd, LPARAM lParam);
bool EnvFlagEnabled(const wchar_t* name);
int TestIntervalMs(const wchar_t* name, int fallbackMs);
bool IsTestModeEnabled();
std::wstring GetEnvironmentValue(const wchar_t* name);
std::wstring WindowClassForCurrentProcess(const wchar_t* base);
bool IsChromeFreezeMockEnabled();
bool AcquireSingleInstanceLock();
void ResumeHeldChromeProcesses();
void HandleHostMessage(ICoreWebView2* sender, const std::wstring& message);
void HandleAppMessage(const std::wstring& type, const std::wstring& message,
                      const ReplyFn& reply);
bool HandleContentMessage(const std::wstring& type, const std::wstring& message,
                          const ReplyFn& reply, int number);
bool HandleIgnoreWordsMessage(const std::wstring& type, const std::wstring& message,
                              const ReplyFn& reply);
void OpenIgnoreWordsWindow();
void HideIgnoreWordsWindow();
LRESULT CALLBACK IgnoreWordsWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
bool IsJapaneseScriptWord(const std::wstring& word);
std::vector<std::wstring> ParseIgnoreWords(const std::wstring& value, bool japanese);
std::vector<std::wstring> ParseIgnoreJapaneseDrawUnit(const std::wstring& value);
bool TryGetStringArrayField(const std::wstring& json,
                            const std::wstring& key,
                            std::vector<std::wstring>& out);
std::wstring JsonStringArray(const std::vector<std::wstring>& values);
bool TryGetStringField(const std::wstring& json, const std::wstring& key, std::wstring& out);
bool TryGetNumberField(const std::wstring& json, const std::wstring& key, double& out);
bool TryGetBoolField(const std::wstring& json,
                     const std::wstring& key,
                     bool defaultValue = false);
LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
const std::vector<std::wstring>& ThemeIds();
int NormalizeCountdownSeconds(double value);
double NormalizeVolume(double value);
std::wstring NormalizeTheme(const std::wstring& value);
std::wstring NormalizeYoloDevice(const std::wstring& value);
std::wstring NormalizeYoloDeviceForCapabilities(
    const std::wstring& value, const WorkoutDeviceCapabilities& capabilities);
std::wstring NextThemeId(const std::wstring& current);
std::wstring Trim(const std::wstring& value);
void PaintCenteredText(HWND hwnd, const wchar_t* text, int fontHeight,
                       const ThemePalette& palette);
ThemePalette GetThemePalette(const std::wstring& theme);
std::wstring QueryRowJson(const std::string& sql,
                          const std::vector<std::string>& parameters,
                          const std::vector<std::string>& rawJsonColumns);
std::wstring LowerWide(const std::wstring& value);
std::vector<std::string> LowerUtf8List(const std::vector<std::wstring>& values);
int RunMessageLoop();
int Run(HINSTANCE hInstance, int nCmdShow);
bool WantsTestSettingsOpen();
bool WantsTestTaskLogOpen();
void ApplyTestTaskSelection(bool english, bool japanese, bool dumbbell,
                            bool squat, bool alphabet);
bool WantsTestDumbbellOpen();
bool WantsTestSquatOpen();
bool WantsTestEnglishOpen();
bool WantsTestJapaneseOpen();
bool WantsTestAlphabetOpen();
UINT SystemDpi();
HWND CreateMainWindow(HINSTANCE hInstance, const wchar_t* className, UINT dpi);
void CreateCountDownWindow(HINSTANCE hInstance, const wchar_t* className, UINT dpi);
bool RegisterWindowClass(HINSTANCE hInstance, const wchar_t* className,
                         WNDPROC procedure, const wchar_t* errorText);
bool RegisterAllWindowClasses(HINSTANCE hInstance, const WindowClasses& classes);
void ApplySettingsFromJson(const std::wstring& values, bool confirm);
void SendSettingsToSettingsWebView();
std::wstring BuildSettingsDataJson();
std::wstring BuildThemeListJson();
void LoadSettings();
std::wstring JsonStringArray(const std::vector<std::wstring>& values);
void SaveSettings();
void OpenSettingWindow();
LRESULT CALLBACK SettingWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
void OpenTaskLogWindow();
void HideTaskLogWindow();
LRESULT CALLBACK TaskLogWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
void OpenEnglishWordLogWindow();
void HideEnglishWordLogWindow();
LRESULT CALLBACK EnglishWordLogWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
bool IsTestDomDumpEnabled();
void WriteTestDomDump(const std::wstring& contents);
void ResetTestDomDump();
void AppendTestMessageLog(const std::wstring& type);
void ExecuteTestCommand(ICoreWebView2* webView, const wchar_t* htmlFile);
std::wstring Utf8ToWide(const std::string& text);
std::string WideToUtf8(const std::wstring& text);
std::wstring JsonEscape(const std::wstring& value);
std::wstring JsLiteral(const std::wstring& value);
const wchar_t* BoolLiteral(bool value);
void ShowTrayMenu(HWND hwnd);
std::wstring NormalizeTtsText(const std::wstring& text);
bool TtsCacheGet(const std::string& lang, const std::string& voice,
                 const std::string& text, std::vector<unsigned char>& audio);
bool TtsCachePut(const std::string& lang, const std::string& voice,
                 const std::string& text, const std::vector<unsigned char>& audio);
bool TtsCacheRemove(const std::string& lang, const std::string& voice,
                    const std::string& text);
void TtsCacheEvict(int64_t maxBytes);
int64_t TtsCacheTotalBytes();
struct TtsTempFiles {
    std::filesystem::path input;
    std::filesystem::path output;
    ~TtsTempFiles();
};
TtsTempFiles MakeTtsTempFiles(const wchar_t* inputExtension,
                              const wchar_t* outputExtension);
bool WriteTtsTempFile(const std::filesystem::path& path,
                      const std::vector<unsigned char>& bytes);
bool ReadTtsTempFile(const std::filesystem::path& path,
                     std::vector<unsigned char>& bytes);
std::wstring QuoteTtsPath(const std::filesystem::path& path);
bool RunTtsFfmpeg(const std::wstring& arguments);
bool ConvertWavToOgg(const std::vector<unsigned char>& wav,
                     std::vector<unsigned char>& ogg);
bool ConvertOggToWav(const std::vector<unsigned char>& ogg,
                     std::vector<unsigned char>& wav);
bool TryGetMockTtsWav(std::vector<unsigned char>& wav);
bool FetchTtsWav(const std::wstring& text, const std::wstring& lang,
                 std::vector<unsigned char>& wav, std::wstring& error);
bool SynthesizeTts(const std::wstring& text,
                   const std::wstring& lang,
                   std::wstring& wavBase64,
                   std::wstring& error);
std::vector<unsigned char> ApplyWavGain(std::vector<unsigned char> wav, double gain);
std::wstring ContentTypeForFile(const std::filesystem::path& path);
ComPtr<ICoreWebView2WebResourceResponse> CreateFileWebResourceResponse(
    ICoreWebView2Environment2* environment,
    const std::filesystem::path& file);
void RegisterWebViewBinding(ICoreWebView2Controller* controller,
                            ICoreWebView2* webView,
                            EventRegistrationToken token);
void UnregisterWebViewBinding(ICoreWebView2Controller* controller);
void BroadcastTheme(const std::wstring& theme);
void RememberBootScript(ICoreWebView2Controller* controller, LPCWSTR id);
void AddBootScript(ICoreWebView2* webView, ICoreWebView2Controller* controller,
                   const std::wstring& theme, WebViewReady onReady);
void RefreshBootScript(ICoreWebView2* webView, ICoreWebView2Controller* controller,
                       const std::wstring& theme);
void SendHostReply(ICoreWebView2* sender,
                   const std::wstring& requestId,
                   const std::wstring& resultJson,
                   const std::wstring& error);
void ConfigureWebViewPermissions(ICoreWebView2* webView);
void ConfigureControllerDefaults(ICoreWebView2Controller* controller);
void ConfigureWebViewResources(ICoreWebView2* webView,
                               ComPtr<ICoreWebView2Environment> environmentRef,
                               ComPtr<ICoreWebView2Environment2> environment2,
                               std::wstring assetFolder, bool hasVirtualHostMapping);
void InstallWebViewBridge(ICoreWebView2* webView, ICoreWebView2Controller* controller,
                          WebViewReady onReady);
void InitializeWebViewEnvironment();
void ReportWebViewError(HWND hwnd, const wchar_t* testDump, const wchar_t* message);
void RequestWebViewController(HWND hwnd, ComPtr<ICoreWebView2Controller>* controllerOut,
                              WebViewReady onReady);
void CreateControllerForWindow(HWND hwnd, ComPtr<ICoreWebView2Controller>* controllerOut,
                               WebViewReady onReady);
void DrainPendingWebViewCreates();
void CancelPendingWebViewCreatesFor(ComPtr<ICoreWebView2Controller>* controllerOut);
void CreateWebView(HWND hwnd, ComPtr<ICoreWebView2Controller>* controllerOut,
                   WebViewReady onReady);
void InstallTestDomDump(ICoreWebView2* webView, const wchar_t* htmlFile);
void PaintThemedWindowBackground(HWND hwnd, HDC hdc);
void InstallMainNavigationVisibility(ICoreWebView2* webView,
                                     ICoreWebView2Controller* controller);
void InstallInitialNavigationVisibility(ICoreWebView2* webView,
                                        ICoreWebView2Controller* controller);
void InstallTaskInputFocus(ICoreWebView2* webView, ICoreWebView2Controller* controller);
void InitializeWebView(HWND hwnd,
                       const wchar_t* htmlFile,
                       ComPtr<ICoreWebView2Controller>* controllerOut);
void PrecreateSettingsWindow();
void InitializeSettingsWebView(HWND hwnd);
void RequestSettingsNavigation();
void InitializeMainWebView(HWND hwnd, TaskType task);
void DestroyMainWebView();
void SuspendMainWebViewForTaskChange();
HRESULT HandleAppWebResourceRequest(
    ComPtr<ICoreWebView2Environment2> environment2,
    ComPtr<ICoreWebView2Environment> environmentRef,
    std::wstring assetFolder, bool hasVirtualHostMapping,
    ICoreWebView2WebResourceRequestedEventArgs* args);
std::wstring GetRandomEnglishWordJson();
std::wstring GetEnglishWordJson(int id);
std::wstring GetRandomMcqJson();
std::wstring GetMcqJson(int id);
std::wstring GetRandomJapaneseWordJson();
std::wstring GetJapaneseWordJson(int id);
std::wstring GetRandomJapaneseDrawUnitJson(const std::wstring& script);
std::wstring GetJapaneseDrawUnitJson(int id);

}  // namespace pomodorolockcpp
