#pragma once

#include <string>
#include <vector>

#include "selection.h"

namespace pomodorolockcpp {

// Each query returns one row per eligible candidate with its attempt count.
// Candidates with no history are still returned with attempts == 0 (LEFT JOIN).
// rangeDays == 0 counts all history; a positive value limits attempts to the
// last N days, including today.
std::vector<SelectionCandidate> GetTaskSelectionCandidates(int rangeDays = 0);
std::vector<SelectionCandidate> GetEnglishSelectionCandidates(int rangeDays = 0);
std::vector<SelectionCandidate> GetJapaneseSelectionCandidates(int rangeDays = 0);
std::vector<SelectionCandidate> GetMcqSelectionCandidates(int rangeDays = 0);
std::vector<SelectionCandidate> GetJapaneseDrawUnitSelectionCandidates(
    const std::wstring& script = L"hiragana", int rangeDays = 0);

// Short aliases used by the integration points.
inline std::vector<SelectionCandidate> GetTaskCandidates(int rangeDays = 0) {
    return GetTaskSelectionCandidates(rangeDays);
}
inline std::vector<SelectionCandidate> GetEnglishCandidates(int rangeDays = 0) {
    return GetEnglishSelectionCandidates(rangeDays);
}
inline std::vector<SelectionCandidate> GetJapaneseCandidates(int rangeDays = 0) {
    return GetJapaneseSelectionCandidates(rangeDays);
}
inline std::vector<SelectionCandidate> GetMcqCandidates(int rangeDays = 0) {
    return GetMcqSelectionCandidates(rangeDays);
}
inline std::vector<SelectionCandidate> GetJapaneseDrawUnitCandidates(
    const std::wstring& script = L"hiragana", int rangeDays = 0) {
    return GetJapaneseDrawUnitSelectionCandidates(script, rangeDays);
}

}  // namespace pomodorolockcpp
