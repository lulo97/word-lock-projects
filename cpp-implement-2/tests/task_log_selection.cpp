#include <catch2/catch_test_macros.hpp>

#include "support/task_log_test_helpers.h"

using namespace pomodorolockcpp;
using namespace pomodorolockcpp::task_log_test;

TEST_CASE("Least-attempted selection favors tasks with fewer sessions all-time",
          "[unit][tasks]") {
    DatabaseGuard databaseGuard;
    SettingsGuard settingsGuard;
    OpenInMemoryDatabase();
    g_settings.tasks = TaskSettings{};
    g_settings.tasks.squatWorkout = false;
    g_nextTaskIndex = 0;

    RecordTaskSession(TaskType::English);
    RecordTaskSession(TaskType::Japanese);
    RecordTaskSession(TaskType::Dumbbell);
    RecordTaskSession(TaskType::Alphabet);

    const std::vector<TaskType> enabled{TaskType::English, TaskType::Mcq,
                                        TaskType::Japanese, TaskType::Dumbbell,
                                        TaskType::Alphabet};
    for (int i = 0; i < 20; ++i) REQUIRE(PickLeastAttemptedTask(enabled) == TaskType::Mcq);
    REQUIRE(GetNextTaskType() == TaskType::Mcq);
}

TEST_CASE("Least-attempted selection counts yesterday and randomizes ties",
          "[unit][tasks]") {
    DatabaseGuard databaseGuard;
    OpenInMemoryDatabase();
    RecordTaskSession(TaskType::English);
    Execute("INSERT INTO task_session (task_id, finished_at) VALUES (1, "
            "strftime('%Y%m%d %H%M%S','now','localtime','-1 day')), (1, "
            "strftime('%Y%m%d %H%M%S','now','localtime','-2 day'))");

    const std::vector<TaskType> enabled{TaskType::English, TaskType::Mcq};
    for (int i = 0; i < 20; ++i) REQUIRE(PickLeastAttemptedTask(enabled) == TaskType::English);

    Execute("DELETE FROM task_session");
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
