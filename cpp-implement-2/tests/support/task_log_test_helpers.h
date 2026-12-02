#pragma once

#include <catch2/catch_test_macros.hpp>

#include "app.h"

namespace pomodorolockcpp::task_log_test {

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

inline void OpenInMemoryDatabase(bool ensureTables = true) {
    REQUIRE(sqlite3_open(":memory:", &g_db) == SQLITE_OK);
    if (ensureTables) EnsureTaskLogTables();
}

inline int ScalarInt(const std::string& sql) {
    sqlite3_stmt* statement = nullptr;
    REQUIRE(sqlite3_prepare_v2(g_db, sql.c_str(), -1, &statement, nullptr) == SQLITE_OK);
    REQUIRE(sqlite3_step(statement) == SQLITE_ROW);
    const int value = sqlite3_column_int(statement, 0);
    sqlite3_finalize(statement);
    return value;
}

inline void Execute(const char* sql) { REQUIRE(ExecuteSql(sql)); }
inline ReplyFn IgnoreReply() {
    return ReplyFn{std::function<void(const std::wstring&, const std::wstring&)>(
        [](const std::wstring&, const std::wstring&) {})};
}

}  // namespace pomodorolockcpp::task_log_test
