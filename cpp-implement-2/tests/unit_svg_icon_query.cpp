#include <catch2/catch_test_macros.hpp>

#include "support/unit_svg_icon_helpers.h"

using namespace pomodorolockcpp;
using namespace svg_icon_test;

TEST_CASE("Word queries expose the stored SVG icon", "[unit][database][svg-icon]") {
    DatabaseGuard databaseGuard;
    SettingsGuard settingsGuard;
    OpenInMemoryDatabase();
    g_settings.ignoreWords = IgnoreWords{};
    REQUIRE(ExecuteSql(
        "CREATE TABLE english_word (id INTEGER PRIMARY KEY, word TEXT NOT NULL, "
        "svg_icon TEXT NOT NULL DEFAULT '')"));
    REQUIRE(ExecuteSql(
        "CREATE TABLE japanese_word (id INTEGER PRIMARY KEY, kanji TEXT NOT NULL, "
        "hiragana TEXT NOT NULL DEFAULT '', katakana TEXT NOT NULL DEFAULT '', "
        "romaji TEXT NOT NULL DEFAULT '', svg_icon TEXT NOT NULL DEFAULT '')"));
    EnsureTaskLogTables();

    char* insert = sqlite3_mprintf(
        "INSERT INTO english_word (id, word, svg_icon) VALUES (1, 'run', %Q), (2, 'apple', %Q)",
        kRunIcon, kAppleIcon);
    REQUIRE(ExecuteSql(insert));
    sqlite3_free(insert);
    insert = sqlite3_mprintf(
        "INSERT INTO japanese_word (id, kanji, hiragana, katakana, romaji, svg_icon) "
        "VALUES (1, '猫', 'ねこ', 'ネコ', 'neko', %Q), "
        "(2, '番号', 'ばんごう', 'バンゴウ', 'bangou', %Q)", kCatIcon, kHashIcon);
    REQUIRE(ExecuteSql(insert));
    sqlite3_free(insert);

    std::wstring svgIcon;
    REQUIRE(TryGetStringField(GetEnglishWordJson(1), L"svg_icon", svgIcon));
    REQUIRE(svgIcon == Utf8ToWide(kRunIcon));
    REQUIRE(svgIcon.find(L"<text") == std::wstring::npos);
    REQUIRE(TryGetStringField(GetJapaneseWordJson(2), L"svg_icon", svgIcon));
    REQUIRE(svgIcon == Utf8ToWide(kHashIcon));
    REQUIRE(svgIcon.find(L"<text") == std::wstring::npos);
    g_settings.ignoreWords.english.push_back(L"run");
    g_settings.ignoreWords.japanese.push_back(L"neko");
    REQUIRE(TryGetStringField(GetRandomEnglishWordJson(), L"svg_icon", svgIcon));
    REQUIRE(svgIcon == Utf8ToWide(kAppleIcon));
    REQUIRE(TryGetStringField(GetRandomJapaneseWordJson(), L"svg_icon", svgIcon));
    REQUIRE(svgIcon == Utf8ToWide(kHashIcon));
}
