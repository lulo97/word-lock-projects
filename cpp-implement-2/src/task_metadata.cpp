#include "app.h"

#include <climits>
#include <random>

namespace wordlock {

namespace {

std::string TaskMetadataName(TaskType task) {
    switch (task) {
        case TaskType::English: return "english";
        case TaskType::Mcq: return "mcq";
        case TaskType::Japanese: return "japanese";
        case TaskType::Dumbbell: return "dumbbell";
        case TaskType::Alphabet: return "alphabet";
        case TaskType::Squat: return "squat";
    }
    return "english";
}

size_t RandomIndex(size_t count) {
    static std::random_device seed;
    static std::mt19937 generator(seed());
    std::uniform_int_distribution<size_t> distribution(0, count - 1);
    return distribution(generator);
}

}  // namespace

// Stable ids follow the TaskType enum. Squat was appended so existing ids
// never change; INSERT OR IGNORE preserves attempts on upgraded databases.
void EnsureTaskMetadataTable() {
    if (g_db == nullptr) return;
    ExecuteSql("CREATE TABLE IF NOT EXISTS task_metadata ("
               "id INTEGER PRIMARY KEY, name TEXT NOT NULL UNIQUE, "
               "attempt INTEGER NOT NULL DEFAULT 0)");

    const char* sql =
        "INSERT OR IGNORE INTO task_metadata (id, name, attempt) VALUES (?, ?, 0)";
    for (int value = 0; value <= static_cast<int>(TaskType::Squat); ++value) {
        sqlite3_stmt* statement = nullptr;
        if (sqlite3_prepare_v2(g_db, sql, -1, &statement, nullptr) != SQLITE_OK) continue;
        const std::string name = TaskMetadataName(static_cast<TaskType>(value));
        sqlite3_bind_int(statement, 1, value);
        sqlite3_bind_text(statement, 2, name.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(statement);
        sqlite3_finalize(statement);
    }
}

int GetTaskAttempt(TaskType task) {
    if (g_db == nullptr) return 0;
    sqlite3_stmt* statement = nullptr;
    const char* sql = "SELECT attempt FROM task_metadata WHERE name = ?";
    if (sqlite3_prepare_v2(g_db, sql, -1, &statement, nullptr) != SQLITE_OK) return 0;
    const std::string name = TaskMetadataName(task);
    sqlite3_bind_text(statement, 1, name.c_str(), -1, SQLITE_TRANSIENT);
    int attempt = 0;
    if (sqlite3_step(statement) == SQLITE_ROW) {
        attempt = sqlite3_column_int(statement, 0);
    }
    sqlite3_finalize(statement);
    return attempt;
}

void RecordTaskAttempt(TaskType task) {
    if (g_db == nullptr) return;
    EnsureTaskMetadataTable();

    sqlite3_stmt* statement = nullptr;
    const char* sql = "UPDATE task_metadata SET attempt = attempt + 1 WHERE name = ?";
    if (sqlite3_prepare_v2(g_db, sql, -1, &statement, nullptr) != SQLITE_OK) return;
    const std::string name = TaskMetadataName(task);
    sqlite3_bind_text(statement, 1, name.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_step(statement);
    sqlite3_finalize(statement);
}

// Pick randomly among the tasks with the fewest completions so usage stays
// evenly distributed without a fixed, predictable order.
TaskType PickLeastAttemptedTask(const std::vector<TaskType>& enabled) {
    if (enabled.empty()) return TaskType::English;

    int lowest = INT_MAX;
    std::vector<TaskType> candidates;
    for (TaskType task : enabled) {
        const int attempt = GetTaskAttempt(task);
        if (attempt < lowest) {
            lowest = attempt;
            candidates.clear();
            candidates.push_back(task);
        } else if (attempt == lowest) {
            candidates.push_back(task);
        }
    }
    return candidates[RandomIndex(candidates.size())];
}

}  // namespace wordlock
