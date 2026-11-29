#include <catch2/catch_test_macros.hpp>

#include "app.h"

using namespace wordlock;

namespace {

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

void OpenInMemoryDatabase() {
    REQUIRE(sqlite3_open(":memory:", &g_db) == SQLITE_OK);
}

}  // namespace

TEST_CASE("task_metadata seeds every task with zero attempts", "[unit][tasks][database]") {
    DatabaseGuard databaseGuard;
    OpenInMemoryDatabase();
    EnsureTaskMetadataTable();

    sqlite3_stmt* statement = nullptr;
    REQUIRE(sqlite3_prepare_v2(g_db, "SELECT COUNT(*) FROM task_metadata", -1,
                               &statement, nullptr) == SQLITE_OK);
    REQUIRE(sqlite3_step(statement) == SQLITE_ROW);
    REQUIRE(sqlite3_column_int(statement, 0) == 6);
    sqlite3_finalize(statement);

    REQUIRE(GetTaskAttempt(TaskType::English) == 0);
    REQUIRE(GetTaskAttempt(TaskType::Mcq) == 0);
    REQUIRE(GetTaskAttempt(TaskType::Japanese) == 0);
    REQUIRE(GetTaskAttempt(TaskType::Dumbbell) == 0);
    REQUIRE(GetTaskAttempt(TaskType::Alphabet) == 0);
    REQUIRE(GetTaskAttempt(TaskType::Squat) == 0);
}

TEST_CASE("RecordTaskAttempt increments only the finished task",
          "[unit][tasks][database]") {
    DatabaseGuard databaseGuard;
    OpenInMemoryDatabase();
    EnsureTaskMetadataTable();

    RecordTaskAttempt(TaskType::Mcq);
    RecordTaskAttempt(TaskType::Mcq);
    REQUIRE(GetTaskAttempt(TaskType::Mcq) == 2);
    REQUIRE(GetTaskAttempt(TaskType::English) == 0);
    REQUIRE(GetTaskAttempt(TaskType::Squat) == 0);
}

TEST_CASE("Least-attempted selection favors tasks with fewer completions",
          "[unit][tasks]") {
    DatabaseGuard databaseGuard;
    OpenInMemoryDatabase();
    EnsureTaskMetadataTable();
    RecordTaskAttempt(TaskType::English);
    RecordTaskAttempt(TaskType::Japanese);

    const std::vector<TaskType> enabled{TaskType::English, TaskType::Mcq,
                                        TaskType::Japanese, TaskType::Dumbbell};
    for (int i = 0; i < 20; ++i) {
        const TaskType picked = PickLeastAttemptedTask(enabled);
        REQUIRE((picked == TaskType::Mcq || picked == TaskType::Dumbbell));
    }
}

TEST_CASE("Least-attempted selection randomizes ties", "[unit][tasks]") {
    DatabaseGuard databaseGuard;
    OpenInMemoryDatabase();
    EnsureTaskMetadataTable();

    const std::vector<TaskType> enabled{TaskType::English, TaskType::Mcq};
    bool sawEnglish = false;
    bool sawMcq = false;
    for (int i = 0; i < 200; ++i) {
        const TaskType picked = PickLeastAttemptedTask(enabled);
        REQUIRE((picked == TaskType::English || picked == TaskType::Mcq));
        sawEnglish = sawEnglish || picked == TaskType::English;
        sawMcq = sawMcq || picked == TaskType::Mcq;
    }
    REQUIRE(sawEnglish);
    REQUIRE(sawMcq);
}

TEST_CASE("GetNextTaskType uses attempt counts when random selection is on",
          "[unit][tasks][database]") {
    DatabaseGuard databaseGuard;
    SettingsGuard settingsGuard;
    OpenInMemoryDatabase();
    EnsureTaskMetadataTable();

    g_settings.tasks = TaskSettings{};
    g_settings.tasks.squatWorkout = false;
    g_nextTaskIndex = 0;

    // Give every enabled task except MCQ at least one completion.
    RecordTaskAttempt(TaskType::English);
    RecordTaskAttempt(TaskType::Japanese);
    RecordTaskAttempt(TaskType::Dumbbell);
    RecordTaskAttempt(TaskType::Alphabet);

    REQUIRE(GetNextTaskType() == TaskType::Mcq);
}
