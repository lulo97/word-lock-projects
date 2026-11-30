#include "app.h"

namespace pomodorolockcpp {

std::wstring GetRandomEnglishWordJson() {
    const auto candidates =
        GetEnglishCandidates(GetAttemptRangeDays(SelectionCategory::English));
    const int id = SelectCandidateForCategory(SelectionCategory::English, "english", candidates);
    return id < 0 ? L"null" : GetEnglishWordJson(id);
}

std::wstring GetEnglishWordJson(int id) {
    return QueryRowJson("SELECT * FROM english_word WHERE id = ?", {std::to_string(id)},
                        {"examples", "examples_vi"});
}

std::wstring GetRandomMcqJson() {
    const auto candidates = GetMcqCandidates(GetAttemptRangeDays(SelectionCategory::Mcq));
    const int id = SelectCandidateForCategory(SelectionCategory::Mcq, "mcq", candidates);
    return id < 0 ? L"null" : GetMcqJson(id);
}

std::wstring GetMcqJson(int id) {
    return QueryRowJson("SELECT * FROM mcq WHERE id = ?", {std::to_string(id)}, {"answers"});
}

std::wstring GetRandomJapaneseWordJson() {
    const auto candidates =
        GetJapaneseCandidates(GetAttemptRangeDays(SelectionCategory::Japanese));
    const int id = SelectCandidateForCategory(SelectionCategory::Japanese, "japanese",
                                              candidates);
    return id < 0 ? L"null" : GetJapaneseWordJson(id);
}

std::wstring GetJapaneseWordJson(int id) {
    return QueryRowJson("SELECT * FROM japanese_word WHERE id = ?", {std::to_string(id)},
                        {"examples", "examples_en", "examples_vi"});
}

}  // namespace pomodorolockcpp
