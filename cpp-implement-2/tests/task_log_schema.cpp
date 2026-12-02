#include <catch2/catch_test_macros.hpp>

#include "support/task_log_test_helpers.h"

using namespace pomodorolockcpp;
using namespace pomodorolockcpp::task_log_test;

TEST_CASE("task log schema seeds every task and drops task_metadata",
          "[unit][tasks][database]") {
    DatabaseGuard databaseGuard;
    OpenInMemoryDatabase(false);
    Execute("CREATE TABLE task_metadata (id INTEGER PRIMARY KEY)");
    EnsureTaskLogTables();
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM sqlite_master WHERE type='table' "
                      "AND name='task_metadata'") == 0);
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_type") == 6);
    for (int v = 0; v <= static_cast<int>(TaskType::Squat); ++v)
        REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_type WHERE id = " + std::to_string(v)) == 1);
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_type WHERE code='squat' AND unit='rep'") == 1);
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_type WHERE code='mcq' AND unit='question'") == 1);
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_type WHERE code='alphabet' AND unit='character'") == 1);
}

TEST_CASE("Task schema indexes item attempts and drops the old progress table",
          "[unit][tasks][database]") {
    DatabaseGuard databaseGuard;
    OpenInMemoryDatabase(false);
    Execute("CREATE TABLE word_show_progress (language TEXT, word_id INTEGER)");
    EnsureTaskLogTables();
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM sqlite_master WHERE type='index' "
                      "AND name='idx_item_task_ref'") == 1);
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM sqlite_master WHERE type='index' "
                      "AND name='idx_item_day'") == 1);
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM sqlite_master WHERE type='table' "
                      "AND name='word_show_progress'") == 0);
}

TEST_CASE("ParseTaskCode only accepts known task codes", "[unit][tasks]") {
    TaskType task = TaskType::Squat;
    REQUIRE(ParseTaskCode(L"english", task));
    REQUIRE(task == TaskType::English);
    REQUIRE(ParseTaskCode(L"mcq", task));
    REQUIRE(task == TaskType::Mcq);
    REQUIRE(ParseTaskCode(L"japanese", task));
    REQUIRE(task == TaskType::Japanese);
    REQUIRE(ParseTaskCode(L"dumbbell", task));
    REQUIRE(task == TaskType::Dumbbell);
    REQUIRE(ParseTaskCode(L"alphabet", task));
    REQUIRE(task == TaskType::Alphabet);
    REQUIRE(ParseTaskCode(L"squat", task));
    REQUIRE(task == TaskType::Squat);
    REQUIRE_FALSE(ParseTaskCode(L"x", task));
    REQUIRE_FALSE(ParseTaskCode(L"", task));
    REQUIRE_FALSE(ParseTaskCode(L"English", task));
    REQUIRE(std::string(TaskCode(TaskType::Squat)) == "squat");
}

TEST_CASE("RecordTaskSession inserts stamped sessions counted today",
          "[unit][tasks][database]") {
    DatabaseGuard databaseGuard;
    OpenInMemoryDatabase();
    RecordTaskSession(TaskType::Mcq);
    RecordTaskSession(TaskType::Mcq);
    RecordTaskSession(TaskType::English);
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_session") == 3);
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_session WHERE length(day) = 8") == 3);
    const std::map<int, int> counts = GetTodaySessionCounts();
    REQUIRE(counts.at(static_cast<int>(TaskType::Mcq)) == 2);
    REQUIRE(counts.at(static_cast<int>(TaskType::English)) == 1);
    REQUIRE(counts.find(static_cast<int>(TaskType::Squat)) == counts.end());
}
