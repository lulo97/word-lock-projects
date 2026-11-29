#include <catch2/catch_test_macros.hpp>

#include "app_harness.h"

namespace {

constexpr char kAlphabetScript[] = R"JS((async function () {
  'use strict';
  function signal(type) { window.app.send(type); }
  function sleep(ms) { return new Promise(function (resolve) { setTimeout(resolve, ms); }); }

  var romaji = document.getElementById('romaji');
  var example = document.getElementById('example');
  for (var i = 0; i < 100 && (!romaji || !romaji.textContent); ++i) await sleep(20);
  if (!romaji || !romaji.textContent || !example || !example.textContent) {
    signal('ka:no-page');
    return;
  }
  signal('ka:page');

  var picked = await window.app.call('kana:getRandom');
  if (!picked || !picked.id || !picked.glyph || !picked.romaji ||
      !Array.isArray(picked.strokes) || picked.strokes.length === 0 ||
      typeof picked.strokes[0] !== 'string') {
    signal('ka:bad-row');
    return;
  }
  signal('ka:row');

  // Every seeded hiragana lives in U+3041..U+309F. Query the whole block
  // through the host so the test does not depend on insert order.
  var count = 0;
  for (var code = 0x3041; code <= 0x309F; ++code) {
    var row = await window.app.call('kana:get', { idValue: String(code) });
    if (row && row.id === code) ++count;
  }
  if (count === 46) signal('ka:46');

  await window.app.call('kana:correct', { idValue: String(picked.id) });
  var progress = await window.app.call('progress:get');
  for (var j = 0; j < progress.length; ++j) {
    if (progress[j].language === 'kana' && progress[j].wordId === picked.id &&
        progress[j].showCount === 1) {
      signal('ka:progress');
      break;
    }
  }
  var saved = await window.app.call('ignoreWords:save',
                                    { english: '', japanese: '', kana: 'あ, い' });
  if (saved && saved.ok) signal('ka:ignore-save');
  var rejected = await window.app.call('ignoreWords:save',
                                       { english: '', japanese: '', kana: 'ああ' });
  if (rejected && rejected.ok === false) signal('ka:ignore-reject');

  var leaks = 0;
  for (var k = 0; k < 80; ++k) {
    var next = await window.app.call('kana:getRandom');
    if (next && (next.glyph === '\u3042' || next.glyph === '\u3044')) ++leaks;
  }
  if (leaks === 0) signal('ka:ignore-filter');
  signal('ka:done');
})();)JS";

}  // namespace

TEST_CASE("Alphabet task loads kana rows and records progress",
          "[alphabet][database][runtime]") {
    REQUIRE(std::filesystem::exists(AppExecutablePath()));

    TestApp::Options options;
    options.args = L"--test-open-alphabet";
    options.commandScript = kAlphabetScript;
    options.wantDomDump = true;
    options.prefix = L"PomodoroLockAlphabet";
    TestApp app(options);

    REQUIRE(WaitForWindow(app.mainClass, true, 4000) != nullptr);
    INFO("DOM dump: " << ReadFile(app.dumpFile));
    REQUIRE(WaitForFileContains(app.dumpFile, "romaji", 5000));

    REQUIRE(WaitForAllMessages(app.messageLog,
                               {"ka:page", "ka:row", "ka:46", "ka:progress",
                                "ka:ignore-save", "ka:ignore-reject", "ka:ignore-filter",
                                "ka:done"},
                               8000));
    INFO("Host messages after wait: " << ReadFile(app.messageLog));
    app.Quit();
}
