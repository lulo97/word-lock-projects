#include "app.h"

#include <algorithm>

namespace pomodorolockcpp {

namespace {

// Task attempts are completed sessions, never word/MCQ item attempts.
std::vector<SelectionCandidate> EnabledTaskCandidates(
    const std::vector<TaskType>& enabled, int rangeDays) {
    std::vector<int> enabledIds;
    for (TaskType task : enabled) {
        enabledIds.push_back(static_cast<int>(task));
    }

    std::vector<SelectionCandidate> candidates;
    for (const SelectionCandidate& candidate : GetTaskCandidates(rangeDays)) {
        if (std::find(enabledIds.begin(), enabledIds.end(), candidate.id) != enabledIds.end()) {
            candidates.push_back(candidate);
        }
    }

    // A database that has not been initialized yet still has a usable list;
    // every task simply has zero attempts.
    if (candidates.empty()) {
        for (int id : enabledIds) {
            candidates.push_back(SelectionCandidate{id, 0});
        }
    }
    return candidates;
}

void SyncLegacyTaskIndex(const std::vector<TaskType>& enabled, int selectedId) {
    for (std::size_t i = 0; i < enabled.size(); ++i) {
        if (static_cast<int>(enabled[i]) == selectedId) {
            g_nextTaskIndex = (static_cast<int>(i) + 1) % kTaskIndexWrap;
            return;
        }
    }
}

}  // namespace

TaskType PickLeastAttemptedTask(const std::vector<TaskType>& enabled) {
    if (enabled.empty()) {
        return TaskType::English;
    }

    const SelectionMethod method = GetSelectionMethod(SelectionCategory::Task);
    // With no database and no test-mode override, keep the original index-based
    // rotation. The configured methods need attempt counts from task_session.
    if (g_db == nullptr && method != SelectionMethod::RoundRobin) {
        const TaskType next = enabled[static_cast<std::size_t>(g_nextTaskIndex) % enabled.size()];
        g_nextTaskIndex = (g_nextTaskIndex + 1) % kTaskIndexWrap;
        return next;
    }

    const std::vector<SelectionCandidate> candidates =
        EnabledTaskCandidates(enabled, GetAttemptRangeDays(SelectionCategory::Task));
    const int id = SelectCandidateForCategory(SelectionCategory::Task, "task", candidates);
    if (id < 0) {
        return enabled.front();
    }
    SyncLegacyTaskIndex(enabled, id);
    return static_cast<TaskType>(id);
}

TaskType GetNextTaskType() {
    std::vector<TaskType> enabled;
    if (g_settings.tasks.englishWord) enabled.push_back(TaskType::English);
    if (g_settings.tasks.multipleChoice) enabled.push_back(TaskType::Mcq);
    if (g_settings.tasks.japaneseWord) enabled.push_back(TaskType::Japanese);
    if (g_settings.tasks.dumbbellWorkout) enabled.push_back(TaskType::Dumbbell);
    if (g_settings.tasks.japaneseAlphabet) enabled.push_back(TaskType::Alphabet);
    if (g_settings.tasks.squatWorkout) enabled.push_back(TaskType::Squat);

    return PickLeastAttemptedTask(enabled);
}

}  // namespace pomodorolockcpp
