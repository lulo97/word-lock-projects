#include <catch2/catch_test_macros.hpp>

#include "app_harness.h"

namespace {

constexpr char kEnglishScript[] = R"JS((async function () {
  'use strict';
  function sleep(ms) { return new Promise(function (resolve) { setTimeout(resolve, ms); }); }
  function signal(type) { window.app.send(type); }
  async function waitForWord() {
    for (var i = 0; i < 100; ++i) {
      var el = document.getElementById('word');
      if (el && el.textContent && el.dataset.id) return el;
      await sleep(20);
    }
    return null;
  }

  var wordEl = await waitForWord();
  if (!wordEl) { signal('en:selection-no-word'); return; }
  var id = Number(wordEl.dataset.id);

  if (window.location.search.indexOf('phase=2') < 0) {
    var info = await window.app.call('db:info');
    if (info && info.inMemory) signal('en:selection-memory');
    window.app.send('task:log', { task: 'english', ref: id });
    await sleep(30);
    var ids = {};
    for (var n = 0; n < 12; ++n) {
      var picked = await window.app.call('word:getRandom');
      if (picked) ids[picked.id] = true;
    }
    if (ids[id] && Object.keys(ids).length >= 3) signal('en:selection-cycle');
    window.location.replace('english.html?phase=2&corrected=' + encodeURIComponent(id));
    return;
  }

  signal('en:selection-phase2');
  var correctedId = Number(new URLSearchParams(window.location.search).get('corrected'));
  var seenCorrected = false;
  var distinct = {};
  for (var k = 0; k < 12; ++k) {
    var next = await window.app.call('word:getRandom');
    if (!next) continue;
    distinct[next.id] = true;
    if (next.id === correctedId) seenCorrected = true;
  }
  if (seenCorrected && Object.keys(distinct).length >= 3) signal('en:selection-persisted');
})();)JS";

constexpr char kJapaneseScript[] = R"JS((async function () {
  'use strict';
  function sleep(ms) { return new Promise(function (resolve) { setTimeout(resolve, ms); }); }
  function signal(type) { window.app.send(type); }
  async function waitForWord() {
    for (var i = 0; i < 100; ++i) {
      var el = document.getElementById('word');
      if (el && el.textContent && el.dataset.id) return el;
      await sleep(20);
    }
    return null;
  }

  var wordEl = await waitForWord();
  if (!wordEl) { signal('jp:selection-no-word'); return; }
  var id = Number(wordEl.dataset.id);

  if (window.location.search.indexOf('phase=2') < 0) {
    var info = await window.app.call('db:info');
    if (info && info.inMemory) signal('jp:selection-memory');
    window.app.send('task:log', { task: 'japanese', ref: id });
    await sleep(30);
    var ids = {};
    for (var n = 0; n < 12; ++n) {
      var picked = await window.app.call('japanese:getRandom');
      if (picked) ids[picked.id] = true;
    }
    if (ids[id] && Object.keys(ids).length >= 3) signal('jp:selection-cycle');
    window.location.replace('japanese.html?phase=2&corrected=' + encodeURIComponent(id));
    return;
  }

  signal('jp:selection-phase2');
  var correctedId = Number(new URLSearchParams(window.location.search).get('corrected'));
  var seenCorrected = false;
  var distinct = {};
  for (var k = 0; k < 12; ++k) {
    var next = await window.app.call('japanese:getRandom');
    if (!next) continue;
    distinct[next.id] = true;
    if (next.id === correctedId) seenCorrected = true;
  }
  if (seenCorrected && Object.keys(distinct).length >= 3) signal('jp:selection-persisted');
})();)JS";

void RunSelectionScenario(const std::wstring& languageTag, const std::wstring& launchArg,
                          const std::string& script,
                          const std::vector<std::string>& requiredMessages) {
    REQUIRE(std::filesystem::exists(AppExecutablePath()));

    TestApp::Options options;
    options.args = launchArg;
    options.commandScript = script;
    options.wantDomDump = true;
    options.prefix = L"PomodoroLockSelection_" + languageTag;
    TestApp app(options);

    REQUIRE(WaitForWindow(app.mainClass, true, 4000) != nullptr);
    REQUIRE(WaitForNonEmptyFile(app.dumpFile, 5000));
    INFO("DOM dump: " << ReadFile(app.dumpFile));
    REQUIRE(WaitForAllMessages(app.messageLog, requiredMessages, 4000));
    INFO("Host messages after wait: " << ReadFile(app.messageLog));
    app.Quit();
}

}  // namespace

TEST_CASE("English task logging and selection work without the progress API",
          "[selection][database][english][runtime]") {
    RunSelectionScenario(L"english", L"--test-open-english", kEnglishScript,
                         {"en:selection-memory", "en:selection-cycle",
                          "en:selection-phase2", "en:selection-persisted"});
}

TEST_CASE("Japanese task logging and selection work without the progress API",
          "[selection][database][japanese][runtime]") {
    RunSelectionScenario(L"japanese", L"--test-open-japanese", kJapaneseScript,
                         {"jp:selection-memory", "jp:selection-cycle",
                          "jp:selection-phase2", "jp:selection-persisted"});
}
