#include <catch2/catch_test_macros.hpp>

#include "app_harness.h"

namespace {

struct WebViewWindowState {
    int total = 0;
    int visible = 0;
};

BOOL CALLBACK CountWebViewWindows(HWND hwnd, LPARAM lParam) {
    auto* state = reinterpret_cast<WebViewWindowState*>(lParam);
    wchar_t className[64]{};
    const int length = GetClassNameW(hwnd, className, _countof(className));
    if (length > 0 && wcsncmp(className, L"Chrome_WidgetWin_", 17) == 0) {
        ++state->total;
        if (IsWindowVisible(hwnd)) {
            ++state->visible;
        }
    }
    return TRUE;
}

WebViewWindowState GetWebViewWindowState(HWND mainWindow) {
    WebViewWindowState state;
    EnumChildWindows(mainWindow, CountWebViewWindows,
                     reinterpret_cast<LPARAM>(&state));
    return state;
}

bool WaitForWebViewVisible(HWND mainWindow, DWORD timeoutMs) {
    const auto deadline = std::chrono::steady_clock::now() +
                          std::chrono::milliseconds(timeoutMs);
    while (std::chrono::steady_clock::now() < deadline) {
        if (GetWebViewWindowState(mainWindow).visible > 0) {
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return false;
}

}  // namespace

TEST_CASE("Task navigation hides the old WebView until the next page loads",
          "[webview][navigation][runtime]") {
    REQUIRE(std::filesystem::exists(AppExecutablePath()));

    TestApp::Options options;
    options.env = {{L"WORDLOCK_TEST_COUNTDOWN_SECONDS", L"1"}};
    options.countdownTickMs = 100;
    options.prefix = L"PomodoroLockNavVisibility";
    TestApp app(options);

    HWND hiddenMain = WaitForWindow(app.mainClass, false, 5000);
    REQUIRE(hiddenMain != nullptr);
    REQUIRE(PostMessageW(hiddenMain, wordlock::kTrayMessage, 0, WM_LBUTTONUP));
    REQUIRE(app.WaitForMessage("word:getRandom", 5000));

    HWND mainWindow = app.Main();
    REQUIRE(mainWindow != nullptr);
    REQUIRE(IsWindowVisible(mainWindow));
    REQUIRE(WaitForWebViewVisible(mainWindow, 3000));

    const WebViewWindowState initial = GetWebViewWindowState(mainWindow);
    INFO("Initial WebView windows: " << initial.total
                                     << ", visible: " << initial.visible);
    REQUIRE(initial.total > 0);
    REQUIRE(initial.visible > 0);

    // WM_CLOSE starts the countdown. The next task page is navigated when the
    // countdown finishes and the main window comes back.
    using Clock = std::chrono::steady_clock;
    const auto closeAt = Clock::now();
    REQUIRE(PostMessageW(mainWindow, WM_CLOSE, 0, 0));
    REQUIRE(WaitForHiddenWindow(mainWindow, 2000));
    REQUIRE(!IsWindowVisible(mainWindow));
    const auto hiddenAt = Clock::now();

    const auto deadline = closeAt + std::chrono::seconds(10);
    bool mainReappeared = false;
    bool oldWebViewStayedVisible = false;
    bool nextPageLoaded = false;
    Clock::time_point mainReappearedAt{};
    Clock::time_point oldWebViewVisibleAt{};
    Clock::time_point nextPageLoadedAt{};
    int visibleSamples = 0;
    int hiddenSamples = 0;

    while (Clock::now() < deadline) {
        const auto sampleAt = Clock::now();
        const std::string messages = ReadFile(app.messageLog);
        if (messages.find("mcq:getRandom") != std::string::npos) {
            nextPageLoaded = true;
            nextPageLoadedAt = sampleAt;
            break;  // The next task's page has requested its content.
        }

        const HWND currentMain = app.Main();
        if (currentMain != nullptr && IsWindowVisible(currentMain)) {
            if (!mainReappeared) {
                mainReappeared = true;
                mainReappearedAt = sampleAt;
            }
            const WebViewWindowState state = GetWebViewWindowState(currentMain);
            if (state.visible > 0) {
                ++visibleSamples;
                if (!oldWebViewStayedVisible) {
                    oldWebViewVisibleAt = sampleAt;
                }
                oldWebViewStayedVisible = true;
            } else {
                ++hiddenSamples;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    const auto elapsedMs = [](Clock::time_point from, Clock::time_point to) {
        return std::chrono::duration_cast<std::chrono::milliseconds>(to - from).count();
    };
    std::string mainVisibleDuration = "n/a";
    if (mainReappeared && nextPageLoaded) {
        mainVisibleDuration = std::to_string(elapsedMs(mainReappearedAt, nextPageLoadedAt)) + "ms";
    }
    std::string oldWebViewDuration = "n/a";
    if (oldWebViewStayedVisible && nextPageLoaded) {
        oldWebViewDuration =
            std::to_string(elapsedMs(oldWebViewVisibleAt, nextPageLoadedAt)) + "ms";
    }
    INFO("Host messages: " << ReadFile(app.messageLog));
    INFO("WM_CLOSE -> main hidden: " << elapsedMs(closeAt, hiddenAt) << "ms");
    INFO("Main visible -> next page script: " << mainVisibleDuration);
    INFO("Old WebView visible -> next page script: " << oldWebViewDuration);
    INFO("Main window reappeared: " << mainReappeared);
    INFO("Visible samples before next page: " << visibleSamples);
    INFO("Hidden samples before next page: " << hiddenSamples);

    REQUIRE(mainReappeared);
    REQUIRE(nextPageLoaded);
    REQUIRE_FALSE(oldWebViewStayedVisible);
    app.Quit();
}
