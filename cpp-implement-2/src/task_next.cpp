#include "app.h"

#include <climits>
#include <random>

namespace wordlock {

namespace {

size_t RandomIndex(size_t count) {
    static std::random_device seed;
    static std::mt19937 generator(seed());
    std::uniform_int_distribution<size_t> distribution(0, count - 1);
    return distribution(generator);
}

}  // namespace

// Fewest finished sessions today wins; random tie-break. A new day resets
// every count to 0 because only today's rows are counted.
TaskType PickLeastAttemptedTask(const std::vector<TaskType>& enabled) {
    if (enabled.empty()) return TaskType::English;
    const std::map<int, int> counts = GetTodaySessionCounts();
    int lowest = INT_MAX;
    std::vector<TaskType> candidates;
    for (TaskType task : enabled) {
        const auto it = counts.find(static_cast<int>(task));
        const int count = it == counts.end() ? 0 : it->second;
        if (count < lowest) {
            lowest = count;
            candidates.clear();
            candidates.push_back(task);
        } else if (count == lowest) {
            candidates.push_back(task);
        }
    }
    return candidates[RandomIndex(candidates.size())];
}

TaskType GetNextTaskType() {
    std::vector<TaskType> enabled;
    if (g_settings.tasks.englishWord) enabled.push_back(TaskType::English);
    if (g_settings.tasks.multipleChoice) enabled.push_back(TaskType::Mcq);
    if (g_settings.tasks.japaneseWord) enabled.push_back(TaskType::Japanese);
    if (g_settings.tasks.dumbbellWorkout) enabled.push_back(TaskType::Dumbbell);
    if (g_settings.tasks.japaneseAlphabet) enabled.push_back(TaskType::Alphabet);
    if (g_settings.tasks.squatWorkout) enabled.push_back(TaskType::Squat);

    if (enabled.empty()) {
        return TaskType::English;
    }

    if (kUseRandomTaskSelection && !IsTestModeEnabled() && g_db != nullptr) {
        return PickLeastAttemptedTask(enabled);
    }

    const TaskType next = enabled[static_cast<size_t>(g_nextTaskIndex) % enabled.size()];
    g_nextTaskIndex = (g_nextTaskIndex + 1) % kTaskIndexWrap;
    return next;
}

}  // namespace wordlock
