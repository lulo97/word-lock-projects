#include <catch2/catch_test_macros.hpp>

#include "app_harness.h"

namespace {

void PressKey(WORD virtualKey) {
    INPUT input[2]{};
    input[0].type = INPUT_KEYBOARD;
    input[0].ki.wVk = virtualKey;
    input[1] = input[0];
    input[1].ki.dwFlags = KEYEVENTF_KEYUP;
    REQUIRE(SendInput(2, input, sizeof(INPUT)) == 2);
}

void OpenTaskLogFromTray(HWND mainWindow) {
    REQUIRE(PostMessageW(mainWindow, pomodorolockcpp::kTrayMessage, 0, WM_RBUTTONUP));
    REQUIRE(WaitForWindow(L"#32768", true, 3000) != nullptr);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    // End plus three Ups reaches Task log in the test-mode menu order.
    PressKey(VK_END);
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    for (int i = 0; i < 3; ++i) {
        PressKey(VK_UP);
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
    }
    PressKey(VK_RETURN);
}

// The command script runs in the Task log WebView. It checks the host reply
// shape and watches the dashboard render the real report data.
constexpr char kTaskLogScript[] = R"JS((function () {
  var reported = false;
  function checkCards() {
    var cards = document.getElementById('cards');
    var text = cards ? cards.textContent : '';
    if (!reported && text.indexOf('Finished tasks') !== -1) {
      reported = true;
      window.app.send('task-log:cards-rendered');
    }
  }
  checkCards();
  var cards = document.getElementById('cards');
  if (cards && window.MutationObserver) {
    var observer = new MutationObserver(checkCards);
    observer.observe(cards, { childList: true, subtree: true, characterData: true });
  }
  window.app.call('report:daily', { days: 1 }).then(function (rows) {
    if (!Array.isArray(rows)) {
      window.app.send('task-log:report-not-array');
      return;
    }
    window.app.send('task-log:report-array');
    var expected = ['day', 'task', 'items', 'sessions', 'left', 'right', 'wrong'];
    var shaped = rows.every(function (row) {
      return expected.every(function (key) { return key in row; });
    });
    if (shaped) window.app.send('task-log:report-shape');
  }).catch(function () { window.app.send('task-log:report-failed'); });
})();)JS";

}  // namespace

TEST_CASE("Tray Task log window renders the daily report",
          "[task-log][window][runtime]") {
    TestApp::Options options;
    options.commandScript = kTaskLogScript;
    options.wantDomDump = true;
    options.prefix = L"PomodoroLockTaskLogWindow";
    TestApp testApp(options);
    const HWND mainWindow = WaitForWindow(testApp.mainClass, false, 5000);
    REQUIRE(mainWindow != nullptr);
    ShowWindow(mainWindow, SW_SHOW);
    UpdateWindow(mainWindow);

    OpenTaskLogFromTray(mainWindow);
    INFO("Host messages: " << ReadFile(testApp.messageLog));
    REQUIRE(WaitForWindow(testApp.taskLogClass, true, 5000) != nullptr);
    REQUIRE(WaitForNonEmptyFile(testApp.dumpFile, 5000));
    REQUIRE(testApp.WaitForMessage("test:task-log-open-requested", 3000));
    REQUIRE(testApp.WaitForMessage("report:daily", 5000));
    REQUIRE(testApp.WaitForMessage("task-log:report-array", 5000));
    REQUIRE(testApp.WaitForMessage("task-log:report-shape", 5000));
    REQUIRE(testApp.WaitForMessage("task-log:cards-rendered", 5000));

    INFO("DOM dump: " << ReadFile(testApp.dumpFile));
    INFO("Host messages: " << ReadFile(testApp.messageLog));
    testApp.Quit();
}
