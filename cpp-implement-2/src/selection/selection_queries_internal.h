#pragma once

#include <algorithm>

#include "app.h"
#include "selection_queries.h"

namespace pomodorolockcpp {
namespace selection_detail {

struct SqlBinding {
    enum class Kind { Int, Text };
    Kind kind = Kind::Int;
    int intValue = 0;
    std::string textValue;

    static SqlBinding Int(int value) {
        SqlBinding binding;
        binding.intValue = value;
        return binding;
    }
    static SqlBinding Text(const std::string& value) {
        SqlBinding binding;
        binding.kind = Kind::Text;
        binding.textValue = value;
        return binding;
    }
};

struct CandidateQuery {
    std::string sql;
    std::vector<SqlBinding> bindings;

    // Attempts are filtered inside the LEFT JOIN so zero-attempt rows survive.
    void AddDate(const std::string& alias, int rangeDays) {
        if (rangeDays <= 0) return;
        sql += " AND " + alias +
               ".day >= strftime('%Y%m%d','now','localtime','-' || ? || ' days')";
        bindings.push_back(SqlBinding::Int(std::max(0, rangeDays - 1)));
    }

    void AddWhere(const std::string& condition,
                  const std::vector<std::string>& values, int repeats = 1) {
        sql += sql.find(" WHERE ") == std::string::npos ? " WHERE " : " AND ";
        sql += condition;
        for (int repeat = 0; repeat < repeats; ++repeat) {
            for (const std::string& value : values) {
                bindings.push_back(SqlBinding::Text(value));
            }
        }
    }
};

inline std::string InList(std::size_t count) {
    std::string sql;
    for (std::size_t i = 0; i < count; ++i) sql += i == 0 ? "?" : ",?";
    return sql;
}

inline bool TableExists(const char* name) {
    if (g_db == nullptr) return false;
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(g_db,
                           "SELECT 1 FROM sqlite_master WHERE type='table' AND name=?",
                           -1, &statement, nullptr) != SQLITE_OK) {
        return false;
    }
    sqlite3_bind_text(statement, 1, name, -1, SQLITE_TRANSIENT);
    const bool found = sqlite3_step(statement) == SQLITE_ROW;
    sqlite3_finalize(statement);
    return found;
}

// Hand-built test databases may predate the task log tables.
inline void EnsureCandidateTables() {
    if (g_db == nullptr) return;
    if (!TableExists("task_item") || !TableExists("task_session") ||
        !TableExists("task_type")) {
        EnsureTaskLogTables();
    }
}

inline std::vector<SelectionCandidate> Run(const CandidateQuery& query) {
    std::vector<SelectionCandidate> candidates;
    if (g_db == nullptr) return candidates;
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(g_db, query.sql.c_str(), -1, &statement, nullptr) != SQLITE_OK) {
        return candidates;
    }
    for (std::size_t i = 0; i < query.bindings.size(); ++i) {
        const SqlBinding& binding = query.bindings[i];
        const int index = static_cast<int>(i + 1);
        if (binding.kind == SqlBinding::Kind::Int) {
            sqlite3_bind_int(statement, index, binding.intValue);
        } else {
            sqlite3_bind_text(statement, index, binding.textValue.c_str(),
                              static_cast<int>(binding.textValue.size()), SQLITE_TRANSIENT);
        }
    }
    while (sqlite3_step(statement) == SQLITE_ROW) {
        candidates.push_back(SelectionCandidate{sqlite3_column_int(statement, 0),
                                                sqlite3_column_int(statement, 1)});
    }
    sqlite3_finalize(statement);
    return candidates;
}

inline std::wstring NormalizeScript(const std::wstring& script) {
    return script.empty() ? std::wstring(L"hiragana") : LowerWide(script);
}

}  // namespace selection_detail
}  // namespace pomodorolockcpp
