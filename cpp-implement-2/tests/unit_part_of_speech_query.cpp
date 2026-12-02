#include <catch2/catch_test_macros.hpp>

#include "support/unit_part_of_speech_helpers.h"

using namespace pomodorolockcpp;
using namespace part_of_speech_test;

TEST_CASE("Word queries expose the stored part of speech",
          "[unit][database][part-of-speech]") {
    DatabaseGuard databaseGuard;
    SettingsGuard settingsGuard;
    OpenInMemoryDatabase();
    g_settings.ignoreWords = IgnoreWords{};
    REQUIRE(ExecuteSql(
        "CREATE TABLE english_word (id INTEGER PRIMARY KEY, word TEXT NOT NULL, "
        "part_of_speech TEXT NOT NULL DEFAULT 'noun')"));
    REQUIRE(ExecuteSql(
        "CREATE TABLE japanese_word (id INTEGER PRIMARY KEY, kanji TEXT NOT NULL, "
        "hiragana TEXT NOT NULL DEFAULT '', katakana TEXT NOT NULL DEFAULT '', "
        "romaji TEXT NOT NULL DEFAULT '', part_of_speech TEXT NOT NULL DEFAULT 'noun')"));
    EnsureTaskLogTables();
    REQUIRE(ExecuteSql(
        "INSERT INTO english_word (id, word, part_of_speech) VALUES "
        "(1, 'run', 'verb'), (2, 'apple', 'noun')"));
    REQUIRE(ExecuteSql(
        "INSERT INTO japanese_word (id, kanji, hiragana, katakana, romaji, part_of_speech) "
        "VALUES (1, '猫', 'ねこ', 'ネコ', 'neko', 'noun'), "
        "(2, '走る', 'はしる', 'ハシル', 'hashiru', 'verb')"));

    std::wstring partOfSpeech;
    REQUIRE(TryGetStringField(GetEnglishWordJson(1), L"part_of_speech", partOfSpeech));
    REQUIRE(partOfSpeech == L"verb");
    REQUIRE(TryGetStringField(GetJapaneseWordJson(2), L"part_of_speech", partOfSpeech));
    REQUIRE(partOfSpeech == L"verb");
    g_settings.ignoreWords.english.push_back(L"run");
    g_settings.ignoreWords.japanese.push_back(L"neko");
    REQUIRE(TryGetStringField(GetRandomEnglishWordJson(), L"part_of_speech", partOfSpeech));
    REQUIRE(partOfSpeech == L"noun");
    REQUIRE(TryGetStringField(GetRandomJapaneseWordJson(), L"part_of_speech", partOfSpeech));
    REQUIRE(partOfSpeech == L"verb");
}
