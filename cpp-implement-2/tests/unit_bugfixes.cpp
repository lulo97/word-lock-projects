#include <catch2/catch_test_macros.hpp>

#include "app.h"

#include <filesystem>

using namespace wordlock;

namespace {

struct DatabaseGuard {
    sqlite3* previous = g_db;
    ~DatabaseGuard() {
        if (g_db != nullptr && g_db != previous) sqlite3_close(g_db);
        g_db = previous;
    }
};

struct SettingsGuard {
    AppSettings previous = g_settings;
    ~SettingsGuard() { g_settings = previous; }
};

sqlite3* OpenInMemoryDatabase() {
    sqlite3* database = nullptr;
    REQUIRE(sqlite3_open(":memory:", &database) == SQLITE_OK);
    g_db = database;
    return database;
}

}  // namespace

TEST_CASE("Japanese ignore filter keeps rows with NULL columns",
          "[unit][database][ignore]") {
    DatabaseGuard databaseGuard;
    SettingsGuard settingsGuard;
    OpenInMemoryDatabase();
    g_settings.ignoreWords = IgnoreWords{};

    REQUIRE(ExecuteSql(
        "CREATE TABLE japanese_word (id INTEGER PRIMARY KEY, kanji TEXT, "
        "hiragana TEXT, katakana TEXT, romaji TEXT)"));
    REQUIRE(ExecuteSql(
        "CREATE TABLE word_show_progress (language TEXT NOT NULL, word_id INTEGER NOT NULL, "
        "show_count INTEGER NOT NULL DEFAULT 0, PRIMARY KEY(language, word_id))"));
    REQUIRE(ExecuteSql(
        "INSERT INTO japanese_word (id, kanji, hiragana, katakana, romaji) VALUES "
        "(1, NULL, NULL, NULL, NULL), (2, '猫', 'ねこ', 'ネコ', 'neko')"));

    g_settings.ignoreWords.japanese.push_back(L"neko");
    const std::wstring json = GetRandomJapaneseWordJson();
    REQUIRE(json.find(L"\"id\":1") != std::wstring::npos);
    REQUIRE(json.find(L"neko") == std::wstring::npos);
}

TEST_CASE("String array lookup matches exact keys", "[unit][json]") {
    std::vector<std::wstring> words;
    const std::wstring json =
        L"{\"englishWord\":true,\"ignoreWords\":{\"english\":[\"run\",\"apple\"]}}";
    REQUIRE(TryGetStringArrayField(json, L"english", words));
    REQUIRE(words.size() == 2);
    REQUIRE(words[0] == L"run");
    REQUIRE(words[1] == L"apple");
}

TEST_CASE("Workout scripts are deployed in task folders", "[unit][assets]") {
    const std::filesystem::path dir = std::filesystem::path(APP_EXE).parent_path();
    REQUIRE(std::filesystem::exists(dir / L"workout" / L"workout-pose.js"));
    REQUIRE(std::filesystem::exists(dir / L"workout" / L"workout-info.js"));
    REQUIRE(std::filesystem::exists(dir / L"workout" / L"calorie-popup.js"));
    REQUIRE(std::filesystem::exists(dir / L"workout" / L"yolo-tracker.js"));
    REQUIRE(std::filesystem::exists(dir / L"dumbbell" / L"rep-counter.js"));
    REQUIRE(std::filesystem::exists(dir / L"dumbbell" / L"overlay.js"));
    REQUIRE(std::filesystem::exists(dir / L"dumbbell" / L"pose-tracker.js"));
    REQUIRE(std::filesystem::exists(dir / L"dumbbell" / L"pose-select.js"));
    REQUIRE(std::filesystem::exists(dir / L"dumbbell" / L"dumbbell.js"));
    REQUIRE(std::filesystem::exists(dir / L"squat" / L"squat-counter.js"));
    REQUIRE(std::filesystem::exists(dir / L"squat" / L"squat.js"));
    REQUIRE(std::filesystem::exists(dir / L"dumbbell.html"));
    REQUIRE(std::filesystem::exists(dir / L"squat.html"));
}

TEST_CASE("WebGPU assets are deployed next to the app", "[unit][assets]") {
    const std::filesystem::path dir = std::filesystem::path(APP_EXE).parent_path();
    const std::filesystem::path runtime = dir / L"onnxruntime";
    REQUIRE(std::filesystem::exists(runtime / L"ort.webgpu.min.js"));
    REQUIRE(std::filesystem::exists(runtime / L"ort-wasm-simd-threaded.jsep.mjs"));
    REQUIRE(std::filesystem::exists(runtime / L"ort-wasm-simd-threaded.jsep.wasm"));
    REQUIRE(std::filesystem::exists(dir / L"yolo11s-pose.onnx"));
    REQUIRE_FALSE(std::filesystem::exists(dir / L"mainScreens.html"));
}
