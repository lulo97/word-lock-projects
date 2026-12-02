#include <catch2/catch_test_macros.hpp>

#include "support/cpu_lerp_ema_reference_helpers.h"

#include <cstdlib>
#include <filesystem>

namespace {
std::filesystem::path RepoRoot() { return std::filesystem::path(SOURCE_ROOT); }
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
    const std::string cmd = "\"node \"" + script.string() + "\" \"" +
                            rawDetections.string() + "\" \"" + out.string() + "\"\"";
    INFO("Command: " << cmd);
    REQUIRE(std::system(cmd.c_str()) == 0);
    REQUIRE(fs::exists(out));
    cpu_lerp_ema_ref::CompareReference(pythonRef, out);
    fs::remove(out, ec);
}
