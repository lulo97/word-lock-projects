#include <catch2/catch_test_macros.hpp>

#include "support/unit_part_of_speech_helpers.h"

using namespace pomodorolockcpp;
using namespace part_of_speech_test;

TEST_CASE("Legacy word tables gain part_of_speech with a noun default",
          "[unit][database][part-of-speech]") {
    DatabaseGuard guard;
    sqlite3* database = OpenInMemoryDatabase();
    REQUIRE(ExecuteSql("CREATE TABLE english_word (id INTEGER PRIMARY KEY, word TEXT NOT NULL)"));
    REQUIRE(ExecuteSql("CREATE TABLE japanese_word (id INTEGER PRIMARY KEY, kanji TEXT NOT NULL)"));
    REQUIRE(ExecuteSql("INSERT INTO english_word (id, word) VALUES (7, 'run')"));
    REQUIRE(ExecuteSql("INSERT INTO japanese_word (id, kanji) VALUES (7, '猫')"));

    std::wstring partOfSpeech;
    REQUIRE_FALSE(TableHasColumn(database, "english_word", "part_of_speech"));
    REQUIRE_FALSE(TryGetStringField(GetEnglishWordJson(7), L"part_of_speech", partOfSpeech));
    REQUIRE(EnsureColumn("english_word", "part_of_speech", "TEXT NOT NULL DEFAULT 'noun'"));
    REQUIRE(EnsureColumn("japanese_word", "part_of_speech", "TEXT NOT NULL DEFAULT 'noun'"));
    REQUIRE(TableHasColumn(database, "english_word", "part_of_speech"));
    REQUIRE(TableHasColumn(database, "japanese_word", "part_of_speech"));
    REQUIRE(EnsureColumn("english_word", "part_of_speech", "TEXT NOT NULL DEFAULT 'noun'"));
    REQUIRE(TryGetStringField(GetEnglishWordJson(7), L"part_of_speech", partOfSpeech));
    REQUIRE(partOfSpeech == L"noun");
    REQUIRE(TryGetStringField(GetJapaneseWordJson(7), L"part_of_speech", partOfSpeech));
    REQUIRE(partOfSpeech == L"noun");
}
