#include "selection.h"

#include <algorithm>
#include <mutex>
#include <random>
#include <unordered_map>

namespace pomodorolockcpp {

namespace {

int RandomIndex(std::size_t count) {
    static thread_local std::mt19937 generator(std::random_device{}());
    std::uniform_int_distribution<std::size_t> distribution(0, count - 1);
    return static_cast<int>(distribution(generator));
}

std::mutex& ContextMutex() {
    static std::mutex mutex;
    return mutex;
}

std::unordered_map<std::string, int>& ContextLastIds() {
    static std::unordered_map<std::string, int> lastIds;
    return lastIds;
}

}  // namespace

int SelectNext(
    const std::vector<SelectionCandidate>& candidates,
    const SelectionOptions& options
) {
    if (candidates.empty()) {
        return -1;
    }

    switch (options.method) {
        case SelectionMethod::RoundRobin: {
            for (std::size_t i = 0; i < candidates.size(); ++i) {
                if (candidates[i].id == options.lastSelectedId) {
                    return candidates[(i + 1) % candidates.size()].id;
                }
            }
            // Unknown (or absent) last pick: start from the first candidate.
            return candidates.front().id;
        }

        case SelectionMethod::Random:
            return candidates[static_cast<std::size_t>(RandomIndex(candidates.size()))].id;

        case SelectionMethod::LeastAttemptsInRange:
        case SelectionMethod::LeastAttemptsAllTime: {
            int lowest = candidates.front().attempts;
            for (const SelectionCandidate& candidate : candidates) {
                lowest = std::min(lowest, candidate.attempts);
            }

            std::vector<int> tied;
            for (const SelectionCandidate& candidate : candidates) {
                if (candidate.attempts == lowest) {
                    tied.push_back(candidate.id);
                }
            }
            // Random tie-break keeps pressure off any one candidate.
            return tied[static_cast<std::size_t>(RandomIndex(tied.size()))];
        }
    }

    return -1;
}

int GetSelectionContextLastId(const std::string& context) {
    std::lock_guard<std::mutex> lock(ContextMutex());
    const auto it = ContextLastIds().find(context);
    return it == ContextLastIds().end() ? -1 : it->second;
}

void SetSelectionContextLastId(const std::string& context, int id) {
    std::lock_guard<std::mutex> lock(ContextMutex());
    ContextLastIds()[context] = id;
}

void ClearSelectionContextLastIds() {
    std::lock_guard<std::mutex> lock(ContextMutex());
    ContextLastIds().clear();
}

}  // namespace pomodorolockcpp
