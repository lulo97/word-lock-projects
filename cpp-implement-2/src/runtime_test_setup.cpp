#include "app.h"

namespace pomodorolockcpp {

void ApplyTestTaskSelection(bool english, bool japanese, bool dumbbell,
                            bool squat, bool alphabet) {
    if (!english && !japanese && !dumbbell && !squat && !alphabet) {
        return;
    }
    g_settings.tasks = TaskSettings{};
    g_settings.tasks.multipleChoice = false;
    g_settings.tasks.englishWord = english;
    g_settings.tasks.japaneseWord = japanese;
    g_settings.tasks.dumbbellWorkout = dumbbell;
    g_settings.tasks.japaneseAlphabet = alphabet;
    g_settings.tasks.squatWorkout = squat;
}

}  // namespace pomodorolockcpp
