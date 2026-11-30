#include "task_log_internal.h"

namespace pomodorolockcpp {

void EnsureTaskLogTables() {
    if (g_db == nullptr) return;
    ExecuteSql("DROP TABLE IF EXISTS task_metadata");
    // The show-count table is fully replaced by task_item; old data is not needed.
    ExecuteSql("DROP TABLE IF EXISTS word_show_progress");
    ExecuteSql("CREATE TABLE IF NOT EXISTS task_type ("
               "id INTEGER PRIMARY KEY, code TEXT NOT NULL UNIQUE, unit TEXT NOT NULL)");
    ExecuteSql("CREATE TABLE IF NOT EXISTS task_session ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "task_id INTEGER NOT NULL REFERENCES task_type(id), "
               "finished_at TEXT NOT NULL, "
               "day TEXT GENERATED ALWAYS AS (substr(finished_at,1,8)) VIRTUAL)");
    ExecuteSql("CREATE INDEX IF NOT EXISTS idx_session_day ON task_session(day, task_id)");
    ExecuteSql("CREATE TABLE IF NOT EXISTS task_item ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "task_id INTEGER NOT NULL REFERENCES task_type(id), "
               "at TEXT NOT NULL, "
               "day TEXT GENERATED ALWAYS AS (substr(at,1,8)) VIRTUAL, "
               "ref_id INTEGER, "
               "side TEXT CHECK (side IN ('left','right')), "
               "choice INTEGER, "
               "is_correct INTEGER CHECK (is_correct IN (0,1)))");
    ExecuteSql("CREATE INDEX IF NOT EXISTS idx_item_day ON task_item(day, task_id)");
    ExecuteSql("CREATE INDEX IF NOT EXISTS idx_item_task_ref ON task_item(task_id, ref_id)");

    for (int v = 0; v <= static_cast<int>(TaskType::Squat); ++v) {
        sqlite3_stmt* statement = nullptr;
        if (sqlite3_prepare_v2(g_db,
                "INSERT OR IGNORE INTO task_type (id, code, unit) VALUES (?, ?, ?)",
                -1, &statement, nullptr) != SQLITE_OK) continue;
        sqlite3_bind_int(statement, 1, v);
        sqlite3_bind_text(statement, 2, TaskCode(static_cast<TaskType>(v)), -1, SQLITE_STATIC);
        sqlite3_bind_text(statement, 3, task_log::UnitOf(v), -1, SQLITE_STATIC);
        sqlite3_step(statement);
        sqlite3_finalize(statement);
    }
}

}  // namespace pomodorolockcpp
