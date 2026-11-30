#pragma once

#include <string>
#include <vector>

namespace pomodorolockcpp {

enum class SelectionMethod {
    RoundRobin,
    Random,
    LeastAttemptsInRange,
    LeastAttemptsAllTime
};

struct SelectionCandidate {
    int id;
    int attempts;
};

struct SelectionOptions {
    SelectionMethod method;
    int lastSelectedId = -1;
};

// Pure algorithm: no database access, no knowledge of any task category.
// Returns -1 when there is nothing to select.
int SelectNext(
    const std::vector<SelectionCandidate>& candidates,
    const SelectionOptions& options
);

// Round Robin needs a remember-the-last-pick cursor. Keep one cursor per
// selection context rather than sharing a single process-wide index.
int GetSelectionContextLastId(const std::string& context);
void SetSelectionContextLastId(const std::string& context, int id);
void ClearSelectionContextLastIds();

}  // namespace pomodorolockcpp
