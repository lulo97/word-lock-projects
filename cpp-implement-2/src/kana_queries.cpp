#include "app.h"

namespace wordlock {

std::wstring GetRandomKanaJson(const std::wstring& script) {
    std::vector<std::string> params{WideToUtf8(script.empty() ? L"hiragana" : script)};
    std::string sql =
        "SELECT k.* FROM kana_character k "
        "LEFT JOIN word_show_progress p ON p.language='kana' AND p.word_id=k.id "
        "WHERE k.script = ?";
    const auto& ignored = g_settings.ignoreWords.kana;
    if (!ignored.empty()) {
        sql += " AND k.glyph NOT IN (";
        for (std::size_t i = 0; i < ignored.size(); ++i) {
            sql += (i == 0 ? "?" : ",?");
            params.push_back(WideToUtf8(ignored[i]));
        }
        sql += ")";
    }
    // Fewest shows first, but a random 0..1.5 bonus lets near-ties swap places.
    sql += " ORDER BY COALESCE(p.show_count,0) + (ABS(RANDOM() % 1000) / 1000.0) * 1.5 ASC LIMIT 1";
    return QueryRowJson(sql, params, {"strokes"});  // "strokes" is already JSON
}

std::wstring GetKanaJson(int id) {
    return QueryRowJson("SELECT * FROM kana_character WHERE id = ?", {std::to_string(id)}, {"strokes"});
}

}  // namespace wordlock
