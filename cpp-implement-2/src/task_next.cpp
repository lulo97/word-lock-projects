#include "app.h"

namespace wordlock {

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

    // The random strategy needs the attempt table. Test mode keeps the
    // deterministic rotation so existing runtime tests remain reproducible.
    if (kUseRandomTaskSelection && !IsTestModeEnabled() && g_db != nullptr) {
        return PickLeastAttemptedTask(enabled);
    }

    const TaskType next = enabled[static_cast<size_t>(g_nextTaskIndex) % enabled.size()];
    g_nextTaskIndex = (g_nextTaskIndex + 1) % kTaskIndexWrap;
    return next;
}

}  // namespace wordlock
