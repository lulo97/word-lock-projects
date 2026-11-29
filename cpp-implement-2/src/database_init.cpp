#include "app.h"
#include "default_icons.h"

namespace wordlock {

void InitializeDatabase() {
    const std::string path = IsTestDataMode()
                                 ? kInMemoryDatabase
                                 : WideToUtf8(GetDataDirectory() + kDatabaseFile);
    if (sqlite3_open(path.c_str(), &g_db) != SQLITE_OK) {
        g_db = nullptr;
        return;
    }

    ExecuteSql("CREATE TABLE IF NOT EXISTS english_word ("
               "id INTEGER PRIMARY KEY, word TEXT NOT NULL, meaning_vi TEXT NOT NULL, "
               "examples TEXT NOT NULL, examples_vi TEXT NOT NULL DEFAULT '[]', "
               "part_of_speech TEXT NOT NULL DEFAULT 'noun', "
               "svg_icon TEXT NOT NULL DEFAULT '')");
    ExecuteSql("CREATE TABLE IF NOT EXISTS mcq ("
               "id INTEGER PRIMARY KEY, question TEXT NOT NULL, answers TEXT NOT NULL, "
               "correct_answer_idx INTEGER NOT NULL, explanation TEXT NOT NULL, "
               "CONSTRAINT chk_mcq_explanation CHECK ("
               "explanation IS NOT NULL AND length(trim(explanation)) > 0))");
    ExecuteSql("CREATE TABLE IF NOT EXISTS japanese_word ("
               "id INTEGER PRIMARY KEY, kanji TEXT NOT NULL, hiragana TEXT NOT NULL, "
               "katakana TEXT NOT NULL, romaji TEXT NOT NULL DEFAULT '', meaning_en TEXT NOT NULL, "
               "examples TEXT NOT NULL, examples_en TEXT NOT NULL DEFAULT '[]', "
               "examples_vi TEXT NOT NULL DEFAULT '[]', "
               "part_of_speech TEXT NOT NULL DEFAULT 'noun', "
               "svg_icon TEXT NOT NULL DEFAULT '')");
    ExecuteSql("CREATE TABLE IF NOT EXISTS word_show_progress ("
               "language TEXT NOT NULL, word_id INTEGER NOT NULL, "
               "show_count INTEGER NOT NULL DEFAULT 0, "
               "PRIMARY KEY(language, word_id))");
    ExecuteSql("CREATE TABLE IF NOT EXISTS tts_cache ("
               "lang TEXT NOT NULL, voice TEXT NOT NULL, text TEXT NOT NULL, "
               "audio BLOB NOT NULL, byte_size INTEGER NOT NULL, "
               "created_at INTEGER NOT NULL, last_used_at INTEGER NOT NULL, "
               "hit_count INTEGER NOT NULL DEFAULT 0, "
               "PRIMARY KEY(lang, voice, text))");
    ExecuteSql("CREATE INDEX IF NOT EXISTS idx_tts_cache_last_used "
               "ON tts_cache(last_used_at)");
    EnsureKanaTable();
    EnsureTaskMetadataTable();

    EnsureColumn("english_word", "examples_vi", "TEXT NOT NULL DEFAULT '[]'");
    EnsureColumn("english_word", "part_of_speech", "TEXT NOT NULL DEFAULT 'noun'");
    EnsureColumn("english_word", "svg_icon", "TEXT NOT NULL DEFAULT ''");
    EnsureColumn("japanese_word", "romaji", "TEXT NOT NULL DEFAULT ''");
    EnsureColumn("japanese_word", "examples_en", "TEXT NOT NULL DEFAULT '[]'");
    EnsureColumn("japanese_word", "examples_vi", "TEXT NOT NULL DEFAULT '[]'");
    EnsureColumn("japanese_word", "part_of_speech", "TEXT NOT NULL DEFAULT 'noun'");
    EnsureColumn("japanese_word", "svg_icon", "TEXT NOT NULL DEFAULT ''");

    auto runSeed = [](const char* sql) {
        char* error = nullptr;
        const int result = sqlite3_exec(g_db, sql, nullptr, nullptr, &error);
        if (error != nullptr) {
            sqlite3_free(error);
        }
        (void)result;
    };

    char* sql = sqlite3_mprintf(
        "INSERT INTO english_word "
        "(id, word, meaning_vi, examples, examples_vi, part_of_speech, svg_icon) VALUES "
        "(0, 'apple', 'quả táo', "
        "'[\"he has an apple\",\"apple is a popular company\",\"an apple a day keep the doctor away\"]', "
        "'[\"anh ấy có một quả táo\",\"Apple là một công ty nổi tiếng\","
        "\"một quả táo mỗi ngày giúp không cần gặp bác sĩ\"]', 'noun', %Q) "
        "ON CONFLICT(id) DO UPDATE SET word=excluded.word, meaning_vi=excluded.meaning_vi, "
        "examples=excluded.examples, examples_vi=excluded.examples_vi, "
        "part_of_speech=excluded.part_of_speech, svg_icon=excluded.svg_icon", kAppleIcon);
    runSeed(sql);
    sqlite3_free(sql);

    runSeed("INSERT OR IGNORE INTO mcq (id, question, answers, correct_answer_idx, explanation) "
            "VALUES (0, '1+1=?', '[\"1\",\"2\",\"3\",\"4\"]', 1, '1+1=2')");

    sql = sqlite3_mprintf(
        "INSERT INTO japanese_word "
        "(id, kanji, hiragana, katakana, romaji, meaning_en, examples, examples_en, "
        "examples_vi, part_of_speech, svg_icon) "
        "VALUES (0, '桜', 'さくら', 'サクラ', 'sakura', 'cherry blossom', "
        "'[\"桜が咲きました。\",\"春に桜を見ます。\"]', "
        "'[\"The cherry blossoms bloomed.\",\"I see cherry blossoms in spring.\"]', "
        "'[\"Hoa anh đào đã nở.\",\"Tôi nhìn hoa anh đào vào mùa xuân.\"]', 'noun', %Q) "
        "ON CONFLICT(id) DO UPDATE SET kanji=excluded.kanji, hiragana=excluded.hiragana, "
        "katakana=excluded.katakana, romaji=excluded.romaji, meaning_en=excluded.meaning_en, "
        "examples=excluded.examples, examples_en=excluded.examples_en, "
        "examples_vi=excluded.examples_vi, part_of_speech=excluded.part_of_speech, "
        "svg_icon=excluded.svg_icon", kCherryBlossomIcon);
    runSeed(sql);
    sqlite3_free(sql);

    SeedKanaData();
    SeedTestData();
}

}  // namespace wordlock
