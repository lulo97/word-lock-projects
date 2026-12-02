#include <catch2/catch_test_macros.hpp>

#include "support/task_log_test_helpers.h"

using namespace pomodorolockcpp;
using namespace pomodorolockcpp::task_log_test;

TEST_CASE("Daily report merges items with session counts and sides",
          "[unit][tasks][database]") {
    DatabaseGuard databaseGuard;
    OpenInMemoryDatabase();
    RecordTaskSession(TaskType::Dumbbell);
    RecordTaskSession(TaskType::Dumbbell);
    REQUIRE(RecordTaskItem(TaskType::Dumbbell, -1, "left", -1));
    REQUIRE(RecordTaskItem(TaskType::Dumbbell, -1, "right", -1));
    REQUIRE(RecordTaskItem(TaskType::Dumbbell, -1, "right", -1));
    REQUIRE(RecordTaskItem(TaskType::Squat, -1, "", -1));

    const std::wstring report = GetDailyReportJson(7);
    REQUIRE(report.find(L"\"task\":\"dumbbell\"") != std::wstring::npos);
    REQUIRE(report.find(L"\"items\":3") != std::wstring::npos);
    REQUIRE(report.find(L"\"sessions\":2") != std::wstring::npos);
    REQUIRE(report.find(L"\"left\":1") != std::wstring::npos);
    REQUIRE(report.find(L"\"right\":2") != std::wstring::npos);
    REQUIRE(report.find(L"\"wrong\":0") != std::wstring::npos);
    REQUIRE(report.find(L"\"task\":\"squat\"") != std::wstring::npos);
    REQUIRE(report.find(L"\"sessions\":0") != std::wstring::npos);
}

TEST_CASE("Host message log handler accepts plain JSON numbers and rejects bad payloads",
          "[unit][tasks][database]") {
    DatabaseGuard databaseGuard;
    OpenInMemoryDatabase();
    REQUIRE(HandleContentMessage(L"task:log", LR"({"task":"english","ref":7})",
                                 IgnoreReply(), -1));
    REQUIRE(HandleContentMessage(L"task:log", LR"({"task":"x","ref":7})",
                                 IgnoreReply(), -1));
    REQUIRE(HandleContentMessage(L"task:log", LR"({"task":"dumbbell","side":"up"})",
                                 IgnoreReply(), -1));
    REQUIRE(HandleContentMessage(L"task:log", LR"({"task":"english","ref":-1})",
                                 IgnoreReply(), -1));
    REQUIRE_FALSE(HandleContentMessage(L"unknown:message", L"{}", IgnoreReply(), -1));
    REQUIRE_FALSE(HandleContentMessage(L"progress:get", L"{}", IgnoreReply(), -1));
    REQUIRE_FALSE(HandleContentMessage(L"word:correct", L"{}", IgnoreReply(), -1));
    REQUIRE_FALSE(HandleContentMessage(L"japanese:correct", L"{}", IgnoreReply(), -1));
    REQUIRE_FALSE(HandleContentMessage(L"japaneseDrawUnit:correct", L"{}", IgnoreReply(), -1));
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_item") == 1);
    REQUIRE(ScalarInt("SELECT ref_id FROM task_item") == 7);
    std::wstring result;
    ReplyFn capture{[&result](const std::wstring& value, const std::wstring&) { result = value; }};
    REQUIRE(HandleContentMessage(L"report:daily", LR"({"days":7})", capture, -1));
    REQUIRE(result.find(L"\"task\":\"english\"") != std::wstring::npos);
}
