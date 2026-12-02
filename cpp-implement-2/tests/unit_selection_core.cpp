#include <catch2/catch_test_macros.hpp>

#include "app.h"

#include <algorithm>
#include <vector>

using namespace pomodorolockcpp;

namespace {
struct ContextGuard {
    ~ContextGuard() { ClearSelectionContextLastIds(); }
};
struct TestModeGuard {
    std::wstring previous;
    explicit TestModeGuard(bool enabled) {
        wchar_t buffer[16]{};
        const DWORD length =
            GetEnvironmentVariableW(kTestModeEnv, buffer, static_cast<DWORD>(std::size(buffer)));
        if (length > 0 && length < std::size(buffer)) previous = buffer;
        SetEnvironmentVariableW(kTestModeEnv, enabled ? L"1" : nullptr);
    }
    ~TestModeGuard() {
        SetEnvironmentVariableW(kTestModeEnv, previous.empty() ? nullptr : previous.c_str());
    }
};
}  // namespace

TEST_CASE("SelectNext handles empty, random, and round-robin candidates",
          "[unit][selection]") {
    const std::vector<SelectionCandidate> empty;
    REQUIRE(SelectNext(empty, SelectionOptions{SelectionMethod::Random}) == -1);
    REQUIRE(SelectNext(empty, SelectionOptions{SelectionMethod::RoundRobin}) == -1);
    const std::vector<SelectionCandidate> candidates{{10, 0}, {11, 0}, {12, 0}};
    bool sawAll = false;
    std::vector<int> seen;
    for (int i = 0; i < 200; ++i) {
        const int id = SelectNext(candidates, SelectionOptions{SelectionMethod::Random});
        REQUIRE((id == 10 || id == 11 || id == 12));
        if (std::find(seen.begin(), seen.end(), id) == seen.end()) seen.push_back(id);
        sawAll = seen.size() == 3;
        if (sawAll) break;
    }
    REQUIRE(sawAll);
    REQUIRE(SelectNext(candidates, SelectionOptions{SelectionMethod::RoundRobin, 10}) == 11);
    REQUIRE(SelectNext(candidates, SelectionOptions{SelectionMethod::RoundRobin, 12}) == 10);
    REQUIRE(SelectNext(candidates, SelectionOptions{SelectionMethod::RoundRobin, -1}) == 10);
    REQUIRE(SelectNext(candidates, SelectionOptions{SelectionMethod::RoundRobin, 999}) == 10);
}

TEST_CASE("SelectNext breaks attempt ties randomly for both least methods",
          "[unit][selection]") {
    const std::vector<SelectionCandidate> candidates{{1, 5}, {2, 1}, {3, 1}, {4, 9}};
    for (SelectionMethod method : {SelectionMethod::LeastAttemptsAllTime,
                                   SelectionMethod::LeastAttemptsInRange}) {
        bool sawTwo = false, sawThree = false;
        for (int i = 0; i < 200; ++i) {
            const int id = SelectNext(candidates, SelectionOptions{method, -1});
            REQUIRE((id == 2 || id == 3));
            sawTwo = sawTwo || id == 2;
            sawThree = sawThree || id == 3;
        }
        REQUIRE(sawTwo);
        REQUIRE(sawThree);
    }
}

TEST_CASE("Round-robin cursors are independent per context", "[unit][selection]") {
    ContextGuard guard;
    ClearSelectionContextLastIds();
    SetSelectionContextLastId("english", 10);
    SetSelectionContextLastId("japaneseDrawUnit:hiragana", 0x3042);
    REQUIRE(GetSelectionContextLastId("english") == 10);
    REQUIRE(GetSelectionContextLastId("japaneseDrawUnit:katakana") == -1);
    ClearSelectionContextLastIds();
    REQUIRE(GetSelectionContextLastId("english") == -1);
}

TEST_CASE("Configuration uses all-time least attempts, test mode uses round robin",
          "[unit][selection]") {
    TestModeGuard guard(false);
    for (SelectionCategory category : {SelectionCategory::Task, SelectionCategory::English,
                                       SelectionCategory::Japanese, SelectionCategory::Mcq,
                                       SelectionCategory::JapaneseDrawUnit}) {
        REQUIRE(GetSelectionMethod(category) == SelectionMethod::LeastAttemptsAllTime);
        REQUIRE(GetAttemptRangeDays(category) == 0);
    }
    {
        TestModeGuard testMode(true);
        for (SelectionCategory category : {SelectionCategory::Task, SelectionCategory::English,
                                           SelectionCategory::Japanese, SelectionCategory::Mcq,
                                           SelectionCategory::JapaneseDrawUnit}) {
            REQUIRE(GetSelectionMethod(category) == SelectionMethod::RoundRobin);
        }
    }
}
