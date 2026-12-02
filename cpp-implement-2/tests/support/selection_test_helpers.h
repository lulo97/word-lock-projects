#pragma once

#include <catch2/catch_test_macros.hpp>

#include "app.h"

#include <algorithm>
#include <map>

namespace pomodorolockcpp::selection_test {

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

inline void Execute(const char* sql) { REQUIRE(ExecuteSql(sql)); }

inline void OpenSelectionDatabase() {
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
    for (int i = 0; i < 3; ++i) REQUIRE(RecordTaskItem(TaskType::English, 10, "", -1));
    REQUIRE(RecordTaskItem(TaskType::Mcq, 30, "", 0));
    for (int i = 0; i < 2; ++i) REQUIRE(RecordTaskItem(TaskType::Alphabet, 0x3042, "", -1));
    REQUIRE(RecordTaskItem(TaskType::Japanese, 21, "", -1));
    RecordTaskSession(TaskType::English);
    RecordTaskSession(TaskType::English);
    Execute("INSERT INTO task_session (task_id, finished_at) VALUES (1, "
            "strftime('%Y%m%d %H%M%S','now','localtime','-1 day')), (1, "
            "strftime('%Y%m%d %H%M%S','now','localtime','-2 day'))");
}

inline std::map<int, int> Counts(const std::vector<SelectionCandidate>& candidates) {
    std::map<int, int> counts;
    for (const SelectionCandidate& candidate : candidates) counts[candidate.id] = candidate.attempts;
    return counts;
}

inline int JsonId(const std::wstring& json) {
    double id = -1;
    REQUIRE(TryGetNumberField(json, L"id", id));
    return static_cast<int>(id);
}

}  // namespace pomodorolockcpp::selection_test
