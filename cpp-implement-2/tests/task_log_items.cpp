#include <catch2/catch_test_macros.hpp>

#include "support/task_log_test_helpers.h"

using namespace pomodorolockcpp;
using namespace pomodorolockcpp::task_log_test;

TEST_CASE("Yesterday's sessions do not count today or in a today-only report",
          "[unit][tasks][database]") {
    DatabaseGuard databaseGuard;
    OpenInMemoryDatabase();
    Execute("INSERT INTO task_session (task_id, finished_at) VALUES (3, "
            "strftime('%Y%m%d %H%M%S','now','localtime','-1 day'))");
    Execute("INSERT INTO task_item (task_id, at) VALUES (3, "
            "strftime('%Y%m%d %H%M%S','now','localtime','-1 day'))");
    REQUIRE(GetTodaySessionCounts().empty());
    REQUIRE(GetDailyReportJson(1) == L"[]");
    const std::wstring report = GetDailyReportJson(2);
    REQUIRE(report.find(L"\"task\":\"dumbbell\"") != std::wstring::npos);
    REQUIRE(report.find(L"\"items\":1") != std::wstring::npos);
}

TEST_CASE("RecordTaskItem validates payloads and stamps correctness",
          "[unit][tasks][database]") {
    DatabaseGuard databaseGuard;
    OpenInMemoryDatabase();
    Execute("CREATE TABLE mcq (id INTEGER PRIMARY KEY, question TEXT, answers TEXT, "
            "correct_answer_idx INTEGER, explanation TEXT)");
    Execute("INSERT INTO mcq (id, question, answers, correct_answer_idx, explanation) "
            "VALUES (0, 'q', '[\"a\",\"b\"]', 1, 'e')");
    REQUIRE(RecordTaskItem(TaskType::Mcq, 0, "", 1));
    REQUIRE(RecordTaskItem(TaskType::Mcq, 0, "", 0));
    REQUIRE(RecordTaskItem(TaskType::Mcq, 999, "", 0));
    REQUIRE_FALSE(RecordTaskItem(TaskType::Mcq, -1, "", 1));
    REQUIRE_FALSE(RecordTaskItem(TaskType::Mcq, 0, "", -1));
    REQUIRE(RecordTaskItem(TaskType::English, 0, "", -1));
    REQUIRE_FALSE(RecordTaskItem(TaskType::English, -1, "", -1));
    REQUIRE(RecordTaskItem(TaskType::Alphabet, 3, "", -1));
    REQUIRE_FALSE(RecordTaskItem(TaskType::Alphabet, -1, "", -1));
    REQUIRE_FALSE(RecordTaskItem(TaskType::Dumbbell, -1, "up", -1));
    REQUIRE(RecordTaskItem(TaskType::Dumbbell, -1, "left", -1));
    REQUIRE(RecordTaskItem(TaskType::Squat, -1, "", -1));
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_item") == 7);
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_item WHERE is_correct = 1") == 2);
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_item WHERE is_correct = 0") == 1);
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_item WHERE is_correct IS NULL") == 4);
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_item WHERE task_id=4 AND is_correct IS NULL") == 1);
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_item WHERE side='left'") == 1);
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_item WHERE task_id=5") == 1);
}
