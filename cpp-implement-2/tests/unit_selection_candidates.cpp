#include <catch2/catch_test_macros.hpp>

#include "support/selection_test_helpers.h"

#include <map>

using namespace pomodorolockcpp;
using namespace pomodorolockcpp::selection_test;

TEST_CASE("Candidate queries count task_item attempts and keep zero-attempt rows",
          "[unit][selection][database]") {
    DatabaseGuard databaseGuard;
    SettingsGuard settingsGuard;
    ContextGuard contextGuard;
    TestModeGuard guard(false);
    OpenSelectionDatabase();
    g_settings.ignoreWords = IgnoreWords{};

    REQUIRE(Counts(GetEnglishCandidates()) == std::map<int, int>{{10, 3}, {11, 0}, {12, 0}});
    REQUIRE(Counts(GetJapaneseCandidates()) == std::map<int, int>{{20, 0}, {21, 1}});
    REQUIRE(Counts(GetMcqCandidates()) == std::map<int, int>{{30, 1}, {31, 0}});
    REQUIRE(Counts(GetJapaneseDrawUnitCandidates(L"hiragana")) ==
            std::map<int, int>{{0x3042, 2}, {0x3044, 0}});
    REQUIRE(Counts(GetJapaneseDrawUnitCandidates(L"katakana")) == std::map<int, int>{{0x30A2, 0}});
    REQUIRE(Counts(GetTaskCandidates()).at(static_cast<int>(TaskType::English)) == 2);
    REQUIRE(Counts(GetTaskCandidates()).at(static_cast<int>(TaskType::Mcq)) == 2);
    REQUIRE(Counts(GetTaskCandidates(1)).at(static_cast<int>(TaskType::Mcq)) == 0);
    REQUIRE(Counts(GetEnglishCandidates(1)).at(10) == 3);
}

TEST_CASE("Candidate queries preserve ignored-word and ignored-japanese-draw-unit filters",
          "[unit][selection][database]") {
    DatabaseGuard databaseGuard;
    SettingsGuard settingsGuard;
    ContextGuard contextGuard;
    TestModeGuard guard(false);
    OpenSelectionDatabase();
    g_settings.ignoreWords = IgnoreWords{};
    g_settings.ignoreWords.english.push_back(L"CHARLIE");
    g_settings.ignoreWords.japanese.push_back(L"inu");
    g_settings.ignoreWords.japaneseDrawUnit.push_back(Utf8ToWide("\xe3\x81\x82"));

    REQUIRE(Counts(GetEnglishCandidates()) == std::map<int, int>{{10, 3}, {11, 0}});
    REQUIRE(Counts(GetJapaneseCandidates()) == std::map<int, int>{{20, 0}});
    const auto units = Counts(GetJapaneseDrawUnitCandidates(L"hiragana"));
    REQUIRE(units.find(0x3042) == units.end());
    REQUIRE(units.at(0x3044) == 0);
}
