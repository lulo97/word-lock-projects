#include "app.h"

namespace wordlock {

int RunMessageLoop() {
    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    UnfreezeChromeOnExit();
    return static_cast<int>(message.wParam);
}

int Run(HINSTANCE hInstance, int nCmdShow) {
    WaitForPreviousInstanceIfRelaunched();
    if (!AcquireSingleInstanceLock()) {
        ResumeHeldChromeProcesses();
        return 0;
    }
    g_hInstance = hInstance;
    const bool testOpenSettings = WantsTestSettingsOpen();
    const bool testOpenDumbbell = WantsTestDumbbellOpen();
    const bool testOpenSquat = WantsTestSquatOpen();
    const bool testOpenEnglish = WantsTestEnglishOpen();
    const bool testOpenJapanese = WantsTestJapaneseOpen();
    const bool testOpenAlphabet = WantsTestAlphabetOpen();
    LoadSettings();
    if (testOpenEnglish || testOpenJapanese || testOpenDumbbell ||
        testOpenSquat || testOpenAlphabet) {
        g_settings.tasks = TaskSettings{};
        g_settings.tasks.multipleChoice = false;
        g_settings.tasks.englishWord = testOpenEnglish;
        g_settings.tasks.japaneseWord = testOpenJapanese;
        g_settings.tasks.dumbbellWorkout = testOpenDumbbell;
        g_settings.tasks.japaneseAlphabet = testOpenAlphabet;
        g_settings.tasks.squatWorkout = testOpenSquat;
    }
    InitializeDatabase();
    SyncAutoStartOnStartup();

    const bool comInitialized = SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED));
    // Warm the single WebView2 environment at startup. Idling after launch no
    // longer leaves the first window's WebView uninitialized.
    if (comInitialized) {
        InitializeWebViewEnvironment();
    }
    if (!IsTestModeEnabled()) {
        StartGpuInfoMonitor();
    }
    if (!SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2)) {
        SetProcessDPIAware();
    }
    if (!IsTestModeEnabled()) {
        ResumeAllChromeProcesses();
    }

    const WindowClasses classes{
        WindowClassForCurrentProcess(kWindowClass),
        WindowClassForCurrentProcess(kCountDownClass),
        WindowClassForCurrentProcess(kSettingClass),
        WindowClassForCurrentProcess(kIgnoreClass)};
    if (!RegisterAllWindowClasses(hInstance, classes)) {
        if (comInitialized) CoUninitialize();
        return 1;
    }

    const UINT dpi = SystemDpi();
    HWND hwnd = CreateMainWindow(hInstance, classes.main.c_str(), dpi);
    if (!hwnd) {
        if (comInitialized) CoUninitialize();
        return 1;
    }
    CreateCountDownWindow(hInstance, classes.countDown.c_str(), dpi);
    PrecreateSettingsWindow();

    SyncChromeFreeze();
    (void)nCmdShow;
    ShowWindow(hwnd, SW_HIDE);
    if (g_countDownWindow) {
        ShowWindow(g_countDownWindow, SW_SHOW);
        UpdateWindow(g_countDownWindow);
    }
    if (testOpenSettings) {
        OpenSettingWindow();
    }
    if (testOpenEnglish || testOpenJapanese || testOpenDumbbell ||
        testOpenSquat || testOpenAlphabet) {
        ShowMainWindow();
    }

    const int result = RunMessageLoop();
    if (comInitialized) {
        CoUninitialize();
    }
    return result;
}

}  // namespace wordlock
