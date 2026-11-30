#include "task_log_internal.h"

namespace pomodorolockcpp {

void RecordTaskSession(TaskType t) {
    if (g_db == nullptr) return;
    const std::string sql =
        std::string("INSERT INTO task_session (task_id, finished_at) VALUES (?, ") +
        task_log::kNow + ")";
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(g_db, sql.c_str(), -1, &statement, nullptr) != SQLITE_OK) return;
    sqlite3_bind_int(statement, 1, static_cast<int>(t));
    sqlite3_step(statement);
    sqlite3_finalize(statement);
}

bool RecordTaskItem(TaskType t, int refId, const std::string& side, int choice) {
    if (g_db == nullptr) return false;
    int correct = -1;  // -1 = NULL
    bool hasSide = false;
    switch (t) {
        case TaskType::Mcq:
            if (refId < 0 || choice < 0) return false;
            correct = task_log::LookupMcqCorrect(refId, choice);
            break;
        case TaskType::English:
        case TaskType::Japanese:
            if (refId < 0) return false;
            correct = 1;  // JS only sends these on a correct answer
            break;
        case TaskType::Alphabet:
            if (refId < 0) return false;
            // Finishing the drawing is the attempt; its score is irrelevant.
            correct = -1;  // NULL
            break;
        case TaskType::Dumbbell:
            if (side != "left" && side != "right") return false;
            hasSide = true;
            break;
        case TaskType::Squat:
            break;
    }
    const std::string sql =
        std::string("INSERT INTO task_item (task_id, at, ref_id, side, choice, is_correct) "
                    "VALUES (?, ") + task_log::kNow + ", ?, ?, ?, ?)";
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(g_db, sql.c_str(), -1, &statement, nullptr) != SQLITE_OK) return false;
    sqlite3_bind_int(statement, 1, static_cast<int>(t));
    task_log::BindIntOrNull(statement, 2, refId >= 0, refId);
    if (hasSide) sqlite3_bind_text(statement, 3, side.c_str(), -1, SQLITE_TRANSIENT);
    else sqlite3_bind_null(statement, 3);
    task_log::BindIntOrNull(statement, 4, t == TaskType::Mcq, choice);
    task_log::BindIntOrNull(statement, 5, correct >= 0, correct);
    const bool ok = sqlite3_step(statement) == SQLITE_DONE;
    sqlite3_finalize(statement);
    return ok;
}

}  // namespace pomodorolockcpp
