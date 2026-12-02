#pragma once

#include <catch2/catch_test_macros.hpp>

#include "app.h"

namespace tts_cache_test {

using namespace pomodorolockcpp;

struct DatabaseGuard {
    sqlite3* previous = g_db;
    ~DatabaseGuard() {
        if (g_db != nullptr && g_db != previous) sqlite3_close(g_db);
        g_db = previous;
    }
};

inline void OpenCacheDatabase() {
    sqlite3* database = nullptr;
    REQUIRE(sqlite3_open(":memory:", &database) == SQLITE_OK);
    g_db = database;
    REQUIRE(ExecuteSql(
        "CREATE TABLE tts_cache ("
        "lang TEXT NOT NULL, voice TEXT NOT NULL, text TEXT NOT NULL, "
        "audio BLOB NOT NULL, byte_size INTEGER NOT NULL, "
        "created_at INTEGER NOT NULL, last_used_at INTEGER NOT NULL, "
        "hit_count INTEGER NOT NULL DEFAULT 0, "
        "PRIMARY KEY(lang, voice, text))"));
    REQUIRE(ExecuteSql("CREATE INDEX idx_tts_cache_last_used ON tts_cache(last_used_at)"));
}

inline int CountRows(const std::string& where) {
    sqlite3_stmt* statement = nullptr;
    const std::string sql = "SELECT COUNT(*) FROM tts_cache WHERE " + where;
    REQUIRE(sqlite3_prepare_v2(g_db, sql.c_str(), -1, &statement, nullptr) == SQLITE_OK);
    REQUIRE(sqlite3_step(statement) == SQLITE_ROW);
    const int count = sqlite3_column_int(statement, 0);
    sqlite3_finalize(statement);
    return count;
}

inline int64_t IntField(const std::string& sql) {
    sqlite3_stmt* statement = nullptr;
    REQUIRE(sqlite3_prepare_v2(g_db, sql.c_str(), -1, &statement, nullptr) == SQLITE_OK);
    REQUIRE(sqlite3_step(statement) == SQLITE_ROW);
    const int64_t value = sqlite3_column_int64(statement, 0);
    sqlite3_finalize(statement);
    return value;
}

inline std::vector<unsigned char> Blob(size_t size, unsigned char first) {
    std::vector<unsigned char> bytes(size);
    for (size_t i = 0; i < size; ++i) bytes[i] = static_cast<unsigned char>(first + i);
    return bytes;
}

}  // namespace tts_cache_test
