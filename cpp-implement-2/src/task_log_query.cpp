#include "task_log_internal.h"

namespace pomodorolockcpp {

std::map<int, int> GetTodaySessionCounts() {
    std::map<int, int> counts;
    if (g_db == nullptr) return counts;
    const std::string sql =
        std::string("SELECT task_id, COUNT(*) FROM task_session WHERE day = ") +
        task_log::kToday + " GROUP BY task_id";
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(g_db, sql.c_str(), -1, &statement, nullptr) != SQLITE_OK) return counts;
    while (sqlite3_step(statement) == SQLITE_ROW) {
        counts[sqlite3_column_int(statement, 0)] = sqlite3_column_int(statement, 1);
    }
    sqlite3_finalize(statement);
    return counts;
}

std::wstring GetDailyReportJson(int days) {
    if (g_db == nullptr) return L"[]";
    // days=1 keeps only today; days=7 reaches back six previous days.
    const char* since = "strftime('%Y%m%d','now','localtime','-' || ? || ' days')";

    // Sessions per (day, code), used to fill the report's sessions field.
    std::map<std::string, int> sessions;
    {
        const std::string sql =
            std::string("SELECT s.day, t.code, COUNT(*) FROM task_session s "
                        "JOIN task_type t ON t.id = s.task_id WHERE s.day >= ") + since +
            " GROUP BY s.day, t.code";
        sqlite3_stmt* statement = nullptr;
        if (sqlite3_prepare_v2(g_db, sql.c_str(), -1, &statement, nullptr) == SQLITE_OK) {
            sqlite3_bind_int(statement, 1, days - 1);
            while (sqlite3_step(statement) == SQLITE_ROW) {
                sessions[task_log::ColumnText(statement, 0) + "|" +
                         task_log::ColumnText(statement, 1)] = sqlite3_column_int(statement, 2);
            }
            sqlite3_finalize(statement);
        }
    }

    std::wstring json = L"[";
    const std::string sql =
        std::string("SELECT i.day, t.code, COUNT(*), "
                    "COALESCE(SUM(i.side='left'),0), COALESCE(SUM(i.side='right'),0), "
                    "COALESCE(SUM(i.is_correct=0),0) "
                    "FROM task_item i JOIN task_type t ON t.id = i.task_id "
                    "WHERE i.day >= ") + since +
        " GROUP BY i.day, t.code ORDER BY i.day DESC, t.code";
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(g_db, sql.c_str(), -1, &statement, nullptr) == SQLITE_OK) {
        sqlite3_bind_int(statement, 1, days - 1);
        bool first = true;
        while (sqlite3_step(statement) == SQLITE_ROW) {
            const std::string day = task_log::ColumnText(statement, 0);
            const std::string code = task_log::ColumnText(statement, 1);
            const auto it = sessions.find(day + "|" + code);
            if (!first) json += L",";
            first = false;
            json += L"{\"day\":" + JsLiteral(Utf8ToWide(day)) +
                    L",\"task\":" + JsLiteral(Utf8ToWide(code)) +
                    L",\"items\":" + std::to_wstring(sqlite3_column_int(statement, 2)) +
                    L",\"sessions\":" +
                    std::to_wstring(it == sessions.end() ? 0 : it->second) +
                    L",\"left\":" + std::to_wstring(sqlite3_column_int(statement, 3)) +
                    L",\"right\":" + std::to_wstring(sqlite3_column_int(statement, 4)) +
                    L",\"wrong\":" + std::to_wstring(sqlite3_column_int(statement, 5)) + L"}";
        }
        sqlite3_finalize(statement);
    }
    return json + L"]";
}

}  // namespace pomodorolockcpp
