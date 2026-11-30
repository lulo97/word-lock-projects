#include "app.h"
#include "japanese_draw_unit_seed.h"

namespace pomodorolockcpp {

void EnsureJapaneseDrawUnitTable() {
    // japanese_draw_unit: a single Japanese learning unit for drawing practice -
    // one hiragana character, one katakana character, or one kanji word.
    ExecuteSql("CREATE TABLE IF NOT EXISTS japanese_draw_unit ("
               "id INTEGER PRIMARY KEY, "  // Unicode code point
               "script TEXT NOT NULL CHECK (script IN ('hiragana','katakana','kanji')), "
               "glyph TEXT NOT NULL UNIQUE CHECK (length(glyph) = 1), "
               "romaji TEXT NOT NULL, "
               "example_word TEXT NOT NULL DEFAULT '', "
               "example_reading TEXT NOT NULL DEFAULT '', "
               "example_meaning TEXT NOT NULL DEFAULT '', "
               "stroke_count INTEGER NOT NULL, "
               "strokes TEXT NOT NULL DEFAULT '[]')");
    ExecuteSql("CREATE INDEX IF NOT EXISTS idx_japanese_draw_unit_script ON japanese_draw_unit(script)");
}

void SeedJapaneseDrawUnitData() {
    if (g_db == nullptr) return;
    ExecuteSql("BEGIN");  // one transaction = fast
    sqlite3_stmt* st = nullptr;
    const char* sql =
        "INSERT INTO japanese_draw_unit (id, script, glyph, romaji, example_word, "
        "example_reading, example_meaning, stroke_count, strokes) "
        "VALUES (?,?,?,?,?,?,?,?,?) ON CONFLICT(id) DO UPDATE SET "
        "romaji=excluded.romaji, example_word=excluded.example_word, "
        "example_reading=excluded.example_reading, example_meaning=excluded.example_meaning, "
        "stroke_count=excluded.stroke_count, strokes=excluded.strokes";
    if (sqlite3_prepare_v2(g_db, sql, -1, &st, nullptr) == SQLITE_OK) {
        for (std::size_t i = 0; i < kJapaneseDrawUnitSeedCount; ++i) {
            const JapaneseDrawUnitSeedRow& r = kJapaneseDrawUnitSeed[i];
            sqlite3_reset(st);
            sqlite3_bind_int(st, 1, r.id);
            sqlite3_bind_text(st, 2, r.script, -1, SQLITE_STATIC);
            sqlite3_bind_text(st, 3, r.glyph, -1, SQLITE_STATIC);
            sqlite3_bind_text(st, 4, r.romaji, -1, SQLITE_STATIC);
            sqlite3_bind_text(st, 5, r.example, -1, SQLITE_STATIC);
            sqlite3_bind_text(st, 6, r.reading, -1, SQLITE_STATIC);
            sqlite3_bind_text(st, 7, r.meaning, -1, SQLITE_STATIC);
            sqlite3_bind_int(st, 8, r.strokeCount);
            sqlite3_bind_text(st, 9, r.strokes, -1, SQLITE_STATIC);
            sqlite3_step(st);
        }
        sqlite3_finalize(st);
    }
    ExecuteSql("COMMIT");
}

}  // namespace pomodorolockcpp
