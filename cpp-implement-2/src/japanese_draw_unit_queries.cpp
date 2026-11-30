#include "app.h"

namespace pomodorolockcpp {

std::wstring GetRandomJapaneseDrawUnitJson(const std::wstring& script) {
    const std::wstring selectedScript =
        script.empty() ? std::wstring(L"hiragana") : LowerWide(script);
    const auto candidates = GetJapaneseDrawUnitCandidates(selectedScript,
                                              GetAttemptRangeDays(SelectionCategory::JapaneseDrawUnit));
    const std::string context = "japaneseDrawUnit:" + WideToUtf8(selectedScript);
    const int id = SelectCandidateForCategory(SelectionCategory::JapaneseDrawUnit, context, candidates);
    return id < 0 ? L"null" : GetJapaneseDrawUnitJson(id);
}

std::wstring GetJapaneseDrawUnitJson(int id) {
    return QueryRowJson("SELECT * FROM japanese_draw_unit WHERE id = ?", {std::to_string(id)}, {"strokes"});
}

}  // namespace pomodorolockcpp
