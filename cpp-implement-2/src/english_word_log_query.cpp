#include "task_log_internal.h"

namespace pomodorolockcpp {

std::wstring GetTodayEnglishWordLogJson() {
    if (g_db == nullptr) return L"[]";
    const std::string sql =
        "SELECT w.id, w.word, COUNT(i.id) "
        "FROM english_word w "
        "LEFT JOIN task_item i ON i.ref_id = w.id AND i.task_id = ? AND i.day = " +
        std::string(task_log::kToday) +
        " GROUP BY w.id, w.word "
        "ORDER BY COUNT(i.id) DESC, w.id ASC";
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(g_db, sql.c_str(), -1, &statement, nullptr) != SQLITE_OK) {
        return L"[]";
    }
    sqlite3_bind_int(statement, 1, static_cast<int>(TaskType::English));
    std::wstring json = L"[";
    bool first = true;
    while (sqlite3_step(statement) == SQLITE_ROW) {
        if (!first) json += L",";
        first = false;
        json += L"{\"id\":" + std::to_wstring(sqlite3_column_int(statement, 0)) +
                L",\"word\":" + JsLiteral(Utf8ToWide(task_log::ColumnText(statement, 1))) +
                L",\"attempts\":" + std::to_wstring(sqlite3_column_int(statement, 2)) + L"}";
    }
    sqlite3_finalize(statement);
    return json + L"]";
}

}  // namespace pomodorolockcpp
