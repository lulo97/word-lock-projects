#include "selection_config.h"

#include "app.h"

namespace wordlock {

const int kDefaultSelectionRangeDays = 7;

SelectionMethod GetSelectionMethod(SelectionCategory category) {
    // Test mode overrides every configured method, keeping the old predictable
    // rotation without scattering test checks through the queries.
    if (IsTestModeEnabled()) {
        return SelectionMethod::RoundRobin;
    }

    switch (category) {
        case SelectionCategory::Task:
        case SelectionCategory::English:
        case SelectionCategory::Japanese:
        case SelectionCategory::Mcq:
        case SelectionCategory::Kana:
            return SelectionMethod::LeastAttemptsAllTime;
    }

    return SelectionMethod::Random;
}

int GetSelectionRangeDays(SelectionCategory category) {
    (void)category;
    return kDefaultSelectionRangeDays;
}

int GetAttemptRangeDays(SelectionCategory category) {
    return GetSelectionMethod(category) == SelectionMethod::LeastAttemptsInRange
               ? GetSelectionRangeDays(category)
               : 0;
}

int SelectCandidateForCategory(
    SelectionCategory category,
    const std::string& context,
    const std::vector<SelectionCandidate>& candidates
) {
    const SelectionOptions options{GetSelectionMethod(category),
                                   GetSelectionContextLastId(context)};
    const int id = SelectNext(candidates, options);
    if (id >= 0) {
        SetSelectionContextLastId(context, id);
    }
    return id;
}

}  // namespace wordlock
