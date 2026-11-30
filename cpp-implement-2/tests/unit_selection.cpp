#include <catch2/catch_test_macros.hpp>

#include "app.h"

#include <algorithm>
#include <map>

using namespace pomodorolockcpp;

namespace {

struct DatabaseGuard {
    sqlite3* previous = g_db;
    ~DatabaseGuard() {
        if (g_db != nullptr && g_db != previous) sqlite3_close(g_db);
        g_db = previous;
    }
};

struct SettingsGuard {
    AppSettings previous = g_settings;
    int nextIndex = g_nextTaskIndex;
    ~SettingsGuard() {
        g_settings = previous;
        g_nextTaskIndex = nextIndex;
    }
};

struct TestModeGuard {
    std::wstring previous;

    explicit TestModeGuard(bool enabled) {
        wchar_t buffer[16]{};
        const DWORD length =
            GetEnvironmentVariableW(kTestModeEnv, buffer, static_cast<DWORD>(std::size(buffer)));
        if (length > 0 && length < std::size(buffer)) previous = buffer;
        SetEnvironmentVariableW(kTestModeEnv, enabled ? L"1" : nullptr);
    }

    ~TestModeGuard() {
        SetEnvironmentVariableW(kTestModeEnv, previous.empty() ? nullptr : previous.c_str());
    }
};

struct ContextGuard {
    ~ContextGuard() { ClearSelectionContextLastIds(); }
};

void Execute(const char* sql) {
    REQUIRE(ExecuteSql(sql));
}

int ScalarInt(const std::string& sql) {
    sqlite3_stmt* statement = nullptr;
    REQUIRE(sqlite3_prepare_v2(g_db, sql.c_str(), -1, &statement, nullptr) == SQLITE_OK);
    REQUIRE(sqlite3_step(statement) == SQLITE_ROW);
    const int value = sqlite3_column_int(statement, 0);
    sqlite3_finalize(statement);
    return value;
}

void OpenSelectionDatabase() {
    REQUIRE(sqlite3_open(":memory:", &g_db) == SQLITE_OK);
    EnsureTaskLogTables();
    EnsureJapaneseDrawUnitTable();
    Execute("CREATE TABLE english_word (id INTEGER PRIMARY KEY, word TEXT NOT NULL, "
            "examples TEXT NOT NULL DEFAULT '[]', examples_vi TEXT NOT NULL DEFAULT '[]')");
    Execute("CREATE TABLE japanese_word (id INTEGER PRIMARY KEY, kanji TEXT NOT NULL, "
            "hiragana TEXT NOT NULL, katakana TEXT NOT NULL, romaji TEXT NOT NULL, "
            "examples TEXT NOT NULL DEFAULT '[]', examples_en TEXT NOT NULL DEFAULT '[]', "
            "examples_vi TEXT NOT NULL DEFAULT '[]')");
    Execute("CREATE TABLE mcq (id INTEGER PRIMARY KEY, question TEXT NOT NULL, "
            "answers TEXT NOT NULL, correct_answer_idx INTEGER NOT NULL, "
            "explanation TEXT NOT NULL)");

    Execute("INSERT INTO english_word (id, word) VALUES (10, 'apple'), (11, 'bravo'), "
            "(12, 'charlie')");
    Execute("INSERT INTO japanese_word (id, kanji, hiragana, katakana, romaji) VALUES "
            "(20, '猫', 'ねこ', 'ネコ', 'neko'), (21, '犬', 'いぬ', 'イヌ', 'inu')");
    Execute("INSERT INTO mcq (id, question, answers, correct_answer_idx, explanation) VALUES "
            "(30, 'one', '[\"a\",\"b\"]', 1, 'eight'), "
            "(31, 'two', '[\"a\",\"b\"]', 0, 'explanation')");
    Execute("INSERT INTO japanese_draw_unit (id, script, glyph, romaji, stroke_count) VALUES "
            "(0x3042, 'hiragana', '\xe3\x81\x82', 'a', 1), "
            "(0x3044, 'hiragana', '\xe3\x81\x84', 'i', 1), "
            "(0x30A2, 'katakana', '\xe3\x82\xa2', 'a', 1)");

    for (int i = 0; i < 3; ++i) {
        REQUIRE(RecordTaskItem(TaskType::English, 10, "", -1));
    }
    REQUIRE(RecordTaskItem(TaskType::Mcq, 30, "", 0));
    for (int i = 0; i < 2; ++i) {
        REQUIRE(RecordTaskItem(TaskType::Alphabet, 0x3042, "", -1));
    }
    REQUIRE(RecordTaskItem(TaskType::Japanese, 21, "", -1));

    RecordTaskSession(TaskType::English);
    RecordTaskSession(TaskType::English);
    Execute("INSERT INTO task_session (task_id, finished_at) VALUES (1, "
            "strftime('%Y%m%d %H%M%S','now','localtime','-1 day')), (1, "
            "strftime('%Y%m%d %H%M%S','now','localtime','-2 day'))");
}

std::map<int, int> Counts(const std::vector<SelectionCandidate>& candidates) {
    std::map<int, int> counts;
    for (const SelectionCandidate& candidate : candidates) {
        counts[candidate.id] = candidate.attempts;
    }
    return counts;
}

int JsonId(const std::wstring& json) {
    double id = -1;
    REQUIRE(TryGetNumberField(json, L"id", id));
    return static_cast<int>(id);
}

}  // namespace

TEST_CASE("SelectNext handles empty, random, and round-robin candidates",
          "[unit][selection]") {
    const std::vector<SelectionCandidate> empty;
    REQUIRE(SelectNext(empty, SelectionOptions{SelectionMethod::Random}) == -1);
    REQUIRE(SelectNext(empty, SelectionOptions{SelectionMethod::RoundRobin}) == -1);

    const std::vector<SelectionCandidate> candidates{{10, 0}, {11, 0}, {12, 0}};
    bool sawAll = false;
    std::vector<int> seen;
    for (int i = 0; i < 200; ++i) {
        const int id = SelectNext(candidates, SelectionOptions{SelectionMethod::Random});
        REQUIRE((id == 10 || id == 11 || id == 12));
        if (std::find(seen.begin(), seen.end(), id) == seen.end()) seen.push_back(id);
        sawAll = seen.size() == 3;
        if (sawAll) break;
    }
    REQUIRE(sawAll);

    REQUIRE(SelectNext(candidates, SelectionOptions{SelectionMethod::RoundRobin, 10}) == 11);
    REQUIRE(SelectNext(candidates, SelectionOptions{SelectionMethod::RoundRobin, 12}) == 10);
    REQUIRE(SelectNext(candidates, SelectionOptions{SelectionMethod::RoundRobin, -1}) == 10);
    REQUIRE(SelectNext(candidates, SelectionOptions{SelectionMethod::RoundRobin, 999}) == 10);
}

TEST_CASE("SelectNext breaks attempt ties randomly for both least methods",
          "[unit][selection]") {
    const std::vector<SelectionCandidate> candidates{{1, 5}, {2, 1}, {3, 1}, {4, 9}};
    for (SelectionMethod method : {SelectionMethod::LeastAttemptsAllTime,
                                   SelectionMethod::LeastAttemptsInRange}) {
        bool sawTwo = false;
        bool sawThree = false;
        for (int i = 0; i < 200; ++i) {
            const int id = SelectNext(candidates, SelectionOptions{method, -1});
            REQUIRE((id == 2 || id == 3));
            sawTwo = sawTwo || id == 2;
            sawThree = sawThree || id == 3;
        }
        REQUIRE(sawTwo);
        REQUIRE(sawThree);
    }
}

TEST_CASE("Round-robin cursors are independent per context", "[unit][selection]") {
    ContextGuard guard;
    ClearSelectionContextLastIds();
    SetSelectionContextLastId("english", 10);
    SetSelectionContextLastId("japaneseDrawUnit:hiragana", 0x3042);
    REQUIRE(GetSelectionContextLastId("english") == 10);
    REQUIRE(GetSelectionContextLastId("japaneseDrawUnit:katakana") == -1);
    REQUIRE(GetSelectionContextLastId("english") == 10);
    ClearSelectionContextLastIds();
    REQUIRE(GetSelectionContextLastId("english") == -1);
}

TEST_CASE("Configuration uses all-time least attempts, test mode uses round robin",
          "[unit][selection]") {
    TestModeGuard guard(false);
    for (SelectionCategory category : {SelectionCategory::Task, SelectionCategory::English,
                                       SelectionCategory::Japanese, SelectionCategory::Mcq,
                                       SelectionCategory::JapaneseDrawUnit}) {
        REQUIRE(GetSelectionMethod(category) == SelectionMethod::LeastAttemptsAllTime);
        REQUIRE(GetAttemptRangeDays(category) == 0);
    }

    {
        TestModeGuard testMode(true);
        for (SelectionCategory category : {SelectionCategory::Task, SelectionCategory::English,
                                           SelectionCategory::Japanese, SelectionCategory::Mcq,
                                           SelectionCategory::JapaneseDrawUnit}) {
            REQUIRE(GetSelectionMethod(category) == SelectionMethod::RoundRobin);
        }
    }
}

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

    // Task counts come from sessions only, and are all-time by default.
    REQUIRE(Counts(GetTaskCandidates()).at(static_cast<int>(TaskType::English)) == 2);
    REQUIRE(Counts(GetTaskCandidates()).at(static_cast<int>(TaskType::Mcq)) == 2);
    // The date condition sits inside the JOIN, so Mcq is kept with count zero.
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
    g_settings.ignoreWords.japaneseDrawUnit = {Utf8ToWide("\xe3\x81\x82"), Utf8ToWide("\xe3\x81\x84"),
                                   Utf8ToWide("\xe3\x82\xa2")};
    REQUIRE(GetRandomEnglishWordJson() == L"null");
    REQUIRE(GetRandomJapaneseWordJson() == L"null");
    REQUIRE(GetRandomJapaneseDrawUnitJson(L"hiragana") == L"null");
}

TEST_CASE("Test mode rotates words and japanese draw units per context", "[unit][selection][database]") {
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

    // Mcq has no sessions but several item attempts; English has one session.
    Execute("DELETE FROM task_session");
    Execute("DELETE FROM task_item WHERE task_id = 1");
    RecordTaskSession(TaskType::English);
    REQUIRE(RecordTaskItem(TaskType::Mcq, 30, "", 0));
    REQUIRE(RecordTaskItem(TaskType::Mcq, 30, "", 1));

    const std::vector<TaskType> enabled{TaskType::English, TaskType::Mcq};
    for (int i = 0; i < 20; ++i) {
        REQUIRE(PickLeastAttemptedTask(enabled) == TaskType::Mcq);
    }
}
