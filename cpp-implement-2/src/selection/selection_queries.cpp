#include "selection_queries.h"

#include "selection_queries_internal.h"

namespace pomodorolockcpp {

namespace {

using namespace selection_detail;

std::vector<std::string> IgnoredJapaneseDrawUnit() {
    std::vector<std::string> values;
    for (const std::wstring& glyph : g_settings.ignoreWords.japaneseDrawUnit) {
        if (!glyph.empty()) values.push_back(WideToUtf8(glyph));
    }
    return values;
}

}  // namespace

std::vector<SelectionCandidate> GetTaskSelectionCandidates(int rangeDays) {
    EnsureCandidateTables();
    CandidateQuery query;
    query.sql = "SELECT t.id, COUNT(s.id) FROM task_type t "
                "LEFT JOIN task_session s ON s.task_id = t.id";
    query.AddDate("s", rangeDays);
    query.sql += " GROUP BY t.id ORDER BY t.id";
    return Run(query);
}

std::vector<SelectionCandidate> GetEnglishSelectionCandidates(int rangeDays) {
    EnsureCandidateTables();
    CandidateQuery query;
    query.sql = "SELECT e.id, COUNT(i.id) FROM english_word e "
                "LEFT JOIN task_item i ON i.ref_id = e.id AND i.task_id = ?";
    query.bindings.push_back(SqlBinding::Int(static_cast<int>(TaskType::English)));
    query.AddDate("i", rangeDays);
    const auto ignored = LowerUtf8List(g_settings.ignoreWords.english);
    if (!ignored.empty()) {
        query.AddWhere("COALESCE(LOWER(e.word),'') NOT IN (" + InList(ignored.size()) + ")",
                       ignored);
    }
    query.sql += " GROUP BY e.id ORDER BY e.id";
    return Run(query);
}

std::vector<SelectionCandidate> GetJapaneseSelectionCandidates(int rangeDays) {
    EnsureCandidateTables();
    CandidateQuery query;
    query.sql = "SELECT j.id, COUNT(i.id) FROM japanese_word j "
                "LEFT JOIN task_item i ON i.ref_id = j.id AND i.task_id = ?";
    query.bindings.push_back(SqlBinding::Int(static_cast<int>(TaskType::Japanese)));
    query.AddDate("i", rangeDays);
    const auto ignored = LowerUtf8List(g_settings.ignoreWords.japanese);
    if (!ignored.empty()) {
        const std::string list = InList(ignored.size());
        query.AddWhere("COALESCE(LOWER(j.kanji),'') NOT IN (" + list + ")"
                       " AND COALESCE(LOWER(j.hiragana),'') NOT IN (" + list + ")"
                       " AND COALESCE(LOWER(j.katakana),'') NOT IN (" + list + ")"
                       " AND COALESCE(LOWER(j.romaji),'') NOT IN (" + list + ")",
                       ignored, 4);
    }
    query.sql += " GROUP BY j.id ORDER BY j.id";
    return Run(query);
}

std::vector<SelectionCandidate> GetMcqSelectionCandidates(int rangeDays) {
    EnsureCandidateTables();
    CandidateQuery query;
    query.sql = "SELECT m.id, COUNT(i.id) FROM mcq m "
                "LEFT JOIN task_item i ON i.ref_id = m.id AND i.task_id = ?";
    query.bindings.push_back(SqlBinding::Int(static_cast<int>(TaskType::Mcq)));
    query.AddDate("i", rangeDays);
    query.sql += " GROUP BY m.id ORDER BY m.id";
    return Run(query);
}

std::vector<SelectionCandidate> GetJapaneseDrawUnitSelectionCandidates(const std::wstring& script,
                                                           int rangeDays) {
    EnsureCandidateTables();
    CandidateQuery query;
    query.sql = "SELECT k.id, COUNT(i.id) FROM japanese_draw_unit k "
                "LEFT JOIN task_item i ON i.ref_id = k.id AND i.task_id = ?";
    query.bindings.push_back(SqlBinding::Int(static_cast<int>(TaskType::Alphabet)));
    query.AddDate("i", rangeDays);
    query.AddWhere("k.script = ?", {WideToUtf8(NormalizeScript(script))});
    const auto ignored = IgnoredJapaneseDrawUnit();
    if (!ignored.empty()) {
        query.AddWhere("k.glyph NOT IN (" + InList(ignored.size()) + ")", ignored);
    }
    query.sql += " GROUP BY k.id ORDER BY k.id";
    return Run(query);
}

}  // namespace pomodorolockcpp
