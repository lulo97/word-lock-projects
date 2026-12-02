#include <catch2/catch_test_macros.hpp>

#include <json.hpp>

#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <stdexcept>
#include <string>
#include <thread>

namespace {

using Json = nlohmann::json;
constexpr double MIN_ACCURACY = 0.90;
constexpr double POINT_TOLERANCE_PX = 10.0;
constexpr double ANGLE_TOLERANCE_DEG = 5.0;

struct Metric {
    int passed = 0;
    int total = 0;
    void add(bool match) { ++total; if (match) ++passed; }
    double accuracy() const { return total == 0 ? 0.0 : static_cast<double>(passed) / total; }
};

std::filesystem::path RepoRoot() {
    return std::filesystem::path(SOURCE_ROOT);
}

Json ReadJson(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    REQUIRE(file.is_open());
    return Json::parse(file);
}

bool GetNumber(const Json& obj, const char* key, double& out) {
    auto it = obj.find(key);
    if (it == obj.end() || it->is_null() || !it->is_number()) return false;
    out = it->get<double>();
    return std::isfinite(out);
}

bool NullableNumberMatches(const Json& ref, const Json& actual, double tol) {
    double a = 0, b = 0;
    bool ha = GetNumber(ref, "angle_ema", a), hb = GetNumber(actual, "angle_ema", b);
    if (!ha || !hb) return ha == hb;
    return std::abs(a - b) <= tol;
}

bool PointMatches(const Json& ref, const Json& actual) {
    double rx = 0, ry = 0, ax = 0, ay = 0;
    bool hrx = GetNumber(ref, "x_float", rx), hry = GetNumber(ref, "y_float", ry);
    bool hax = GetNumber(actual, "x_float", ax), hay = GetNumber(actual, "y_float", ay);
    if (!hrx && !hry && !hax && !hay) return true;
    if (!hrx || !hry || !hax || !hay) return false;
    double dx = rx - ax, dy = ry - ay;
    return std::sqrt(dx * dx + dy * dy) <= POINT_TOLERANCE_PX;
}

void CompareReference(const std::filesystem::path& pythonPath,
                      const std::filesystem::path& cppPath) {
    INFO("Python reference: " << pythonPath.string());
    INFO("C++ result: " << cppPath.string());
    Json py = ReadJson(pythonPath);
    Json cpp = ReadJson(cppPath);

    REQUIRE(py.at("width") == cpp.at("width"));
    REQUIRE(py.at("height") == cpp.at("height"));
    REQUIRE(std::abs(py.at("fps").get<double>() - cpp.at("fps").get<double>()) < 0.001);
    REQUIRE(py.at("total_frames") == cpp.at("total_frames"));
    const auto& pyFrames = py.at("frames");
    const auto& cppFrames = cpp.at("frames");
    REQUIRE(pyFrames.size() == cppFrames.size());

    std::map<int, const Json*> cppByFrame;
    for (const auto& f : cppFrames) {
        int idx = f.at("frame").get<int>();
        REQUIRE(cppByFrame.emplace(idx, &f).second);
    }

    Metric inference, visibility, stage, reps, angle, landmark;
    const std::array<std::string, 2> sides = {"left", "right"};
    const std::array<std::string, 3> points = {"shoulder", "elbow", "wrist"};

    for (const auto& ref : pyFrames) {
        int idx = ref.at("frame").get<int>();
        auto it = cppByFrame.find(idx);
        REQUIRE(it != cppByFrame.end());
        const Json& got = *it->second;
        REQUIRE(std::abs(ref.at("time_sec").get<double>() - got.at("time_sec").get<double>()) < 0.001);
        inference.add(ref.at("inferred_this_frame") == got.at("inferred_this_frame"));
        for (const auto& side : sides) {
            const Json& ra = ref.at(side);
            const Json& ca = got.at(side);
            visibility.add(ra.at("visible") == ca.at("visible"));
            stage.add(ra.at("stage") == ca.at("stage"));
            reps.add(ra.at("reps") == ca.at("reps"));
            angle.add(NullableNumberMatches(ra, ca, ANGLE_TOLERANCE_DEG));
            for (const auto& name : points) {
                landmark.add(PointMatches(ra.at("points").at(name), ca.at("points").at(name)));
            }
        }
    }

    INFO("Inference accuracy: " << inference.accuracy() * 100.0 << "%");
    INFO("Visibility accuracy: " << visibility.accuracy() * 100.0 << "%");
    INFO("Stage accuracy: " << stage.accuracy() * 100.0 << "%");
    INFO("Repetition accuracy: " << reps.accuracy() * 100.0 << "%");
    INFO("Angle accuracy: " << angle.accuracy() * 100.0 << "%");
    INFO("Landmark accuracy: " << landmark.accuracy() * 100.0 << "%");
    REQUIRE(inference.accuracy() > MIN_ACCURACY);
    REQUIRE(visibility.accuracy() > MIN_ACCURACY);
    REQUIRE(stage.accuracy() > MIN_ACCURACY);
    REQUIRE(reps.accuracy() > MIN_ACCURACY);
    REQUIRE(angle.accuracy() > MIN_ACCURACY);
    REQUIRE(landmark.accuracy() > MIN_ACCURACY);
}

}  // namespace

TEST_CASE("CPU Lerp EMA logic matches Python reference above 90 percent (headless)",
          "[cpu-lerp-ema][reference][node]") {
    namespace fs = std::filesystem;
    const fs::path repo = RepoRoot();
    const fs::path script = repo / "tests" / "node" / "cpu_lerp_ema_replay.js";
    const fs::path rawDetections = repo / "tests" / "data" / "cpu_lerp_ema" / "raw_detections.json";
    const fs::path pythonRef = repo / "tests" / "data" / "cpu_lerp_ema" / "reference_points.json";
    REQUIRE(fs::exists(script));
    REQUIRE(fs::exists(rawDetections));
    REQUIRE(fs::exists(pythonRef));

    const fs::path out = fs::temp_directory_path() / "cpu_lerp_ema_headless.json";
    std::error_code ec;
    fs::remove(out, ec);

    // The outer quotes are needed so cmd.exe keeps the inner quotes.
    const std::string cmd = "\"node \"" + script.string() + "\" \"" +
                            rawDetections.string() + "\" \"" + out.string() + "\"\"";
    INFO("Command: " << cmd);
    REQUIRE(std::system(cmd.c_str()) == 0);
    REQUIRE(fs::exists(out));

    CompareReference(pythonRef, out);
    fs::remove(out, ec);
}
