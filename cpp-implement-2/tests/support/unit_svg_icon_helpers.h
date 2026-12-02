#pragma once

#include <catch2/catch_test_macros.hpp>

#include "app.h"

namespace svg_icon_test {

using namespace pomodorolockcpp;

struct DatabaseGuard {
    sqlite3* previous = g_db;
    ~DatabaseGuard() {
        if (g_db != nullptr && g_db != previous) sqlite3_close(g_db);
        g_db = previous;
    }
};

struct SettingsGuard {
    AppSettings previous = g_settings;
    ~SettingsGuard() { g_settings = previous; }
};

inline sqlite3* OpenInMemoryDatabase() {
    sqlite3* database = nullptr;
    REQUIRE(sqlite3_open(":memory:", &database) == SQLITE_OK);
    g_db = database;
    return database;
}

inline bool TableHasColumn(sqlite3* database, const char* table, const char* column) {
    const std::string sql = std::string("PRAGMA table_info(") + table + ")";
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(database, sql.c_str(), -1, &statement, nullptr) != SQLITE_OK) return false;
    bool found = false;
    while (sqlite3_step(statement) == SQLITE_ROW) {
        const unsigned char* name = sqlite3_column_text(statement, 1);
        if (name != nullptr && strcmp(reinterpret_cast<const char*>(name), column) == 0) {
            found = true;
            break;
        }
    }
    sqlite3_finalize(statement);
    return found;
}

inline constexpr char kRunIcon[] =
    R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64"><circle cx="40" cy="16" r="6" fill="#2563eb"/><path d="M18 50l10-14 10 4 8-12M28 36l-8-10 12-6" fill="none" stroke="#2563eb" stroke-width="4" stroke-linecap="round" stroke-linejoin="round"/></svg>)SVG";
inline constexpr char kAppleIcon[] =
    R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64"><circle cx="32" cy="36" r="20" fill="#dc2626"/><path d="M32 16c0-6 4-10 10-12" fill="none" stroke="#7c2d12" stroke-width="4" stroke-linecap="round"/></svg>)SVG";
inline constexpr char kCatIcon[] =
    R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64"><path d="M14 27l3-14 12 8h6l12-8 3 14c3 13-6 23-18 23S11 40 14 27z" fill="#f59e0b"/><circle cx="25" cy="34" r="3" fill="#1f2937"/><circle cx="39" cy="34" r="3" fill="#1f2937"/></svg>)SVG";
inline constexpr char kHashIcon[] =
    R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64"><path d="M24 10l-4 44M44 10l-4 44M12 25h40M10 41h40" fill="none" stroke="#2563eb" stroke-width="5" stroke-linecap="round"/></svg>)SVG";

}  // namespace svg_icon_test
