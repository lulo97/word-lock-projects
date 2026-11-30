#pragma once

#include "selection.h"

namespace wordlock {

enum class SelectionCategory {
    Task,
    English,
    Japanese,
    Mcq,
    Kana,
    // Convenience aliases for callers that spell these names differently.
    MCQ = Mcq,
    Alphabet = Kana
};

// How many days LeastAttemptsInRange looks back when a category is configured
// to use it. The algorithm itself never sees this value; the query layer does.
extern const int kDefaultSelectionRangeDays;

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

}  // namespace wordlock
