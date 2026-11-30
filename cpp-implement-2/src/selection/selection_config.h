#pragma once

#include "selection.h"

namespace pomodorolockcpp {

enum class SelectionCategory {
    Task,
    English,
    Japanese,
    Mcq,
    JapaneseDrawUnit,
    // Convenience aliases for callers that spell these names differently.
    MCQ = Mcq,
    Alphabet = JapaneseDrawUnit
};

// How many days LeastAttemptsInRange looks back when a category is configured
// to use it. The value is declared in src/config/config.h. The algorithm itself
// never sees it; the query layer does.

SelectionMethod GetSelectionMethod(SelectionCategory category);
int GetSelectionRangeDays(SelectionCategory category);

// Returns 0 for all-time methods so the query layer omits its date condition.
int GetAttemptRangeDays(SelectionCategory category);

// Configured method + per-context cursor + the pure engine, in one place.
int SelectCandidateForCategory(
    SelectionCategory category,
    const std::string& context,
    const std::vector<SelectionCandidate>& candidates
);

}  // namespace pomodorolockcpp
