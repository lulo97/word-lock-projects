#include "app.h"

namespace pomodorolockcpp {

std::wstring GetRandomKanaJson(const std::wstring& script) {
    const std::wstring selectedScript =
        script.empty() ? std::wstring(L"hiragana") : LowerWide(script);
    const auto candidates = GetKanaCandidates(selectedScript,
                                              GetAttemptRangeDays(SelectionCategory::Kana));
    const std::string context = "kana:" + WideToUtf8(selectedScript);
    const int id = SelectCandidateForCategory(SelectionCategory::Kana, context, candidates);
    return id < 0 ? L"null" : GetKanaJson(id);
}

std::wstring GetKanaJson(int id) {
    return QueryRowJson("SELECT * FROM kana_character WHERE id = ?", {std::to_string(id)}, {"strokes"});
}

}  // namespace pomodorolockcpp
