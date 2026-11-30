#include <catch2/catch_test_macros.hpp>

#include "app.h"

using namespace pomodorolockcpp;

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

void OpenInMemoryDatabase(bool ensureTables = true) {
    REQUIRE(sqlite3_open(":memory:", &g_db) == SQLITE_OK);
    if (ensureTables) EnsureTaskLogTables();
}

int ScalarInt(const std::string& sql) {
    sqlite3_stmt* statement = nullptr;
    REQUIRE(sqlite3_prepare_v2(g_db, sql.c_str(), -1, &statement, nullptr) == SQLITE_OK);
    REQUIRE(sqlite3_step(statement) == SQLITE_ROW);
    const int value = sqlite3_column_int(statement, 0);
    sqlite3_finalize(statement);
    return value;
}

void Execute(const char* sql) {
    REQUIRE(ExecuteSql(sql));
}

ReplyFn IgnoreReply{[](const std::wstring&, const std::wstring&) {}};

}  // namespace

TEST_CASE("task log schema seeds every task and drops task_metadata",
          "[unit][tasks][database]") {
    DatabaseGuard databaseGuard;
    OpenInMemoryDatabase(false);
    Execute("CREATE TABLE task_metadata (id INTEGER PRIMARY KEY)");
    EnsureTaskLogTables();

    REQUIRE(ScalarInt("SELECT COUNT(*) FROM sqlite_master WHERE type='table' "
                      "AND name='task_metadata'") == 0);
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_type") == 6);
    for (int v = 0; v <= static_cast<int>(TaskType::Squat); ++v) {
        REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_type WHERE id = " +
                          std::to_string(v)) == 1);
    }
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_type WHERE code='squat' "
                      "AND unit='rep'") == 1);
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_type WHERE code='mcq' "
                      "AND unit='question'") == 1);
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_type WHERE code='alphabet' "
                      "AND unit='character'") == 1);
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

TEST_CASE("Yesterday's sessions do not count today or in a today-only report",
          "[unit][tasks][database]") {
    DatabaseGuard databaseGuard;
    OpenInMemoryDatabase();

    Execute("INSERT INTO task_session (task_id, finished_at) VALUES (3, "
            "strftime('%Y%m%d %H%M%S','now','localtime','-1 day'))");
    Execute("INSERT INTO task_item (task_id, at) VALUES (3, "
            "strftime('%Y%m%d %H%M%S','now','localtime','-1 day'))");

    REQUIRE(GetTodaySessionCounts().empty());
    // The report window subtracts days - 1, so one day means today only.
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

    REQUIRE(RecordTaskItem(TaskType::Mcq, 0, "", 1));   // right answer
    REQUIRE(RecordTaskItem(TaskType::Mcq, 0, "", 0));   // wrong answer
    REQUIRE(RecordTaskItem(TaskType::Mcq, 999, "", 0)); // unknown id -> NULL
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
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_item WHERE task_id=4 "
                      "AND is_correct IS NULL") == 1);
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_item WHERE side='left'") == 1);
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_item WHERE task_id=5") == 1);
}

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
                                 IgnoreReply, -1));
    REQUIRE(HandleContentMessage(L"task:log", LR"({"task":"x","ref":7})",
                                 IgnoreReply, -1));
    REQUIRE(HandleContentMessage(L"task:log", LR"({"task":"dumbbell","side":"up"})",
                                 IgnoreReply, -1));
    REQUIRE(HandleContentMessage(L"task:log", LR"({"task":"english","ref":-1})",
                                 IgnoreReply, -1));
    REQUIRE_FALSE(HandleContentMessage(L"unknown:message", L"{}", IgnoreReply, -1));
    REQUIRE_FALSE(HandleContentMessage(L"progress:get", L"{}", IgnoreReply, -1));
    REQUIRE_FALSE(HandleContentMessage(L"word:correct", L"{}", IgnoreReply, -1));
    REQUIRE_FALSE(HandleContentMessage(L"japanese:correct", L"{}", IgnoreReply, -1));
    REQUIRE_FALSE(HandleContentMessage(L"japaneseDrawUnit:correct", L"{}", IgnoreReply, -1));
    REQUIRE(ScalarInt("SELECT COUNT(*) FROM task_item") == 1);
    REQUIRE(ScalarInt("SELECT ref_id FROM task_item") == 7);

    std::wstring result;
    ReplyFn capture{[&result](const std::wstring& value, const std::wstring&) {
        result = value;
    }};
    REQUIRE(HandleContentMessage(L"report:daily", LR"({"days":7})", capture, -1));
    REQUIRE(result.find(L"\"task\":\"english\"") != std::wstring::npos);
}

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
    for (int i = 0; i < 20; ++i) {
        REQUIRE(PickLeastAttemptedTask(enabled) == TaskType::Mcq);
    }
    REQUIRE(GetNextTaskType() == TaskType::Mcq);
}

TEST_CASE("Least-attempted selection counts yesterday and randomizes ties",
          "[unit][tasks]") {
    DatabaseGuard databaseGuard;
    OpenInMemoryDatabase();

    // Task selection uses all-time session counts, so yesterday still counts.
    RecordTaskSession(TaskType::English);
    Execute("INSERT INTO task_session (task_id, finished_at) VALUES (1, "
            "strftime('%Y%m%d %H%M%S','now','localtime','-1 day')), (1, "
            "strftime('%Y%m%d %H%M%S','now','localtime','-2 day'))");

    const std::vector<TaskType> enabled{TaskType::English, TaskType::Mcq};
    for (int i = 0; i < 20; ++i) {
        REQUIRE(PickLeastAttemptedTask(enabled) == TaskType::English);
    }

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
