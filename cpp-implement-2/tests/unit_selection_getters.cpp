#include <catch2/catch_test_macros.hpp>

#include "support/selection_test_helpers.h"

using namespace pomodorolockcpp;
using namespace pomodorolockcpp::selection_test;

TEST_CASE("Getters choose least-attempted candidates and return null when none remain",
          "[unit][selection][database]") {
    DatabaseGuard databaseGuard;
    SettingsGuard settingsGuard;
    ContextGuard contextGuard;
    TestModeGuard guard(false);
    OpenSelectionDatabase();
    g_settings.ignoreWords = IgnoreWords{};

    for (int i = 0; i < 50; ++i) {
        REQUIRE(JsonId(GetRandomEnglishWordJson()) != 10);
        REQUIRE(JsonId(GetRandomMcqJson()) != 30);
        REQUIRE(JsonId(GetRandomJapaneseDrawUnitJson(L"hiragana")) != 0x3042);
    }

    g_settings.ignoreWords.english = {L"apple", L"bravo", L"charlie"};
    g_settings.ignoreWords.japanese = {L"neko", L"inu"};
    g_settings.ignoreWords.japaneseDrawUnit = {Utf8ToWide("\xe3\x81\x82"),
                                               Utf8ToWide("\xe3\x81\x84"),
                                               Utf8ToWide("\xe3\x82\xa2")};
    REQUIRE(GetRandomEnglishWordJson() == L"null");
    REQUIRE(GetRandomJapaneseWordJson() == L"null");
    REQUIRE(GetRandomJapaneseDrawUnitJson(L"hiragana") == L"null");
}

TEST_CASE("Test mode rotates words and japanese draw units per context",
          "[unit][selection][database]") {
    DatabaseGuard databaseGuard;
    SettingsGuard settingsGuard;
    ContextGuard contextGuard;
    TestModeGuard guard(true);
    OpenSelectionDatabase();
    g_settings.ignoreWords = IgnoreWords{};
    ClearSelectionContextLastIds();

    REQUIRE(JsonId(GetRandomEnglishWordJson()) == 10);
    REQUIRE(JsonId(GetRandomEnglishWordJson()) == 11);
    REQUIRE(JsonId(GetRandomEnglishWordJson()) == 12);
    REQUIRE(JsonId(GetRandomEnglishWordJson()) == 10);
    REQUIRE(JsonId(GetRandomJapaneseDrawUnitJson(L"hiragana")) == 0x3042);
    REQUIRE(JsonId(GetRandomJapaneseDrawUnitJson(L"katakana")) == 0x30A2);
    REQUIRE(JsonId(GetRandomJapaneseDrawUnitJson(L"hiragana")) == 0x3044);
    REQUIRE(JsonId(GetRandomJapaneseDrawUnitJson(L"katakana")) == 0x30A2);
}

TEST_CASE("Task selection uses sessions, not item attempts", "[unit][selection][database]") {
    DatabaseGuard databaseGuard;
    SettingsGuard settingsGuard;
    ContextGuard contextGuard;
    TestModeGuard guard(false);
    OpenSelectionDatabase();
    g_settings.tasks = TaskSettings{};
    Execute("DELETE FROM task_session");
    Execute("DELETE FROM task_item WHERE task_id = 1");
    RecordTaskSession(TaskType::English);
    REQUIRE(RecordTaskItem(TaskType::Mcq, 30, "", 0));
    REQUIRE(RecordTaskItem(TaskType::Mcq, 30, "", 1));
    const std::vector<TaskType> enabled{TaskType::English, TaskType::Mcq};
    for (int i = 0; i < 20; ++i) REQUIRE(PickLeastAttemptedTask(enabled) == TaskType::Mcq);
}
