#include "task_log_internal.h"

namespace pomodorolockcpp {

namespace task_log {

const char* kNow = "strftime('%Y%m%d %H%M%S','now','localtime')";
const char* kToday = "strftime('%Y%m%d','now','localtime')";

const char* UnitOf(int v) {
    switch (static_cast<TaskType>(v)) {
        case TaskType::English:
        case TaskType::Japanese: return "word";
        case TaskType::Mcq: return "question";
        case TaskType::Alphabet: return "character";
        case TaskType::Dumbbell:
        case TaskType::Squat: return "rep";
    }
    return "word";
}

std::string ColumnText(sqlite3_stmt* statement, int column) {
    const unsigned char* text = sqlite3_column_text(statement, column);
    return text == nullptr ? std::string() : reinterpret_cast<const char*>(text);
}

void BindIntOrNull(sqlite3_stmt* statement, int index, bool hasValue, int value) {
    if (hasValue) sqlite3_bind_int(statement, index, value);
    else sqlite3_bind_null(statement, index);
}

// 1 / 0 for a known question, -1 when the id does not exist.
int LookupMcqCorrect(int id, int choice) {
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(g_db, "SELECT correct_answer_idx FROM mcq WHERE id = ?",
                           -1, &statement, nullptr) != SQLITE_OK) return -1;
    sqlite3_bind_int(statement, 1, id);
    int result = -1;
    if (sqlite3_step(statement) == SQLITE_ROW) {
        result = sqlite3_column_int(statement, 0) == choice ? 1 : 0;
    }
    sqlite3_finalize(statement);
    return result;
}

}  // namespace task_log

const char* TaskCode(TaskType t) {
    switch (t) {
        case TaskType::English: return "english";
        case TaskType::Mcq: return "mcq";
        case TaskType::Japanese: return "japanese";
        case TaskType::Dumbbell: return "dumbbell";
        case TaskType::Alphabet: return "alphabet";
        case TaskType::Squat: return "squat";
    }
    return "english";
}

bool ParseTaskCode(const std::wstring& code, TaskType& out) {
    for (int v = 0; v <= static_cast<int>(TaskType::Squat); ++v) {
        if (code == Utf8ToWide(TaskCode(static_cast<TaskType>(v)))) {
            out = static_cast<TaskType>(v);
            return true;
        }
    }
    return false;
}

}  // namespace pomodorolockcpp
