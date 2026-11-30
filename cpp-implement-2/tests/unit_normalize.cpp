#include <catch2/catch_test_macros.hpp>

#include <limits>

#include "app.h"

using namespace pomodorolockcpp;

TEST_CASE("Countdown seconds are normalized to a safe range", "[unit][normalize]") {
    REQUIRE(NormalizeCountdownSeconds(12.4) == 12);
    REQUIRE(NormalizeCountdownSeconds(12.5) == 13);
    REQUIRE(NormalizeCountdownSeconds(0.0) == 1);
    REQUIRE(NormalizeCountdownSeconds(-3.0) == 1);
    REQUIRE(NormalizeCountdownSeconds(9999.0) == 3600);
    REQUIRE(NormalizeCountdownSeconds(std::numeric_limits<double>::quiet_NaN()) == 60);
}

TEST_CASE("Volume is quantized to half steps in the range 0..4", "[unit][normalize]") {
    REQUIRE(NormalizeVolume(0.6) == 0.5);
    REQUIRE(NormalizeVolume(1.3) == 1.5);
    REQUIRE(NormalizeVolume(-1.0) == 0.0);
    REQUIRE(NormalizeVolume(9.0) == 4.0);
    REQUIRE(NormalizeVolume(std::numeric_limits<double>::infinity()) == 1.0);
}

TEST_CASE("Workout device ids normalize to cpu, igpu, or gpu", "[unit][normalize]") {
    REQUIRE(NormalizeYoloDevice(L"CPU") == L"cpu");
    REQUIRE(NormalizeYoloDevice(L"iGpU") == L"igpu");
    REQUIRE(NormalizeYoloDevice(L"gpu") == L"gpu");
    REQUIRE(NormalizeYoloDevice(L"unknown") == L"gpu");

    const std::wstring cpu = BrowserArgumentsForDevice(L"cpu");
    const std::wstring igpu = BrowserArgumentsForDevice(L"igpu");
    const std::wstring gpu = BrowserArgumentsForDevice(L"gpu");
    REQUIRE(cpu.find(L"--disable-gpu") != std::wstring::npos);
    REQUIRE(igpu.find(L"--force_low_power_gpu") != std::wstring::npos);
    REQUIRE(igpu.find(L"--force_high_performance_gpu") == std::wstring::npos);
    REQUIRE(gpu.find(L"--force_high_performance_gpu") != std::wstring::npos);
    REQUIRE(gpu.find(L"--gpu-vendor-id=0x10de") != std::wstring::npos);
}

TEST_CASE("Workout devices fall back to hardware that is present",
          "[unit][normalize][hardware]") {
    const WorkoutDeviceCapabilities none{false, false};
    const WorkoutDeviceCapabilities igpuOnly{true, false};
    const WorkoutDeviceCapabilities gpuOnly{false, true};

    REQUIRE(NormalizeYoloDeviceForCapabilities(L"cpu", none) == L"cpu");
    REQUIRE(NormalizeYoloDeviceForCapabilities(L"igpu", none) == L"cpu");
    REQUIRE(NormalizeYoloDeviceForCapabilities(L"gpu", none) == L"cpu");
    REQUIRE(NormalizeYoloDeviceForCapabilities(L"gpu", igpuOnly) == L"igpu");
    REQUIRE(NormalizeYoloDeviceForCapabilities(L"igpu", gpuOnly) == L"gpu");
    REQUIRE(NormalizeYoloDeviceForCapabilities(L"gpu", gpuOnly) == L"gpu");
}

TEST_CASE("GPU model name is reduced to its model number", "[unit][gpu]") {
    REQUIRE(ExtractGpuNumber("NVIDIA GeForce RTX 4050 Laptop GPU") == L"4050");
    REQUIRE(ExtractGpuNumber("NVIDIA GeForce RTX 4090") == L"4090");
    REQUIRE(ExtractGpuNumber("No digits here") == L"");
    REQUIRE(ExtractGpuNumber("") == L"");
}

TEST_CASE("Theme ids normalize and cycle deterministically", "[unit][normalize]") {
    REQUIRE(ThemeIds().size() == 10);
    REQUIRE(NormalizeTheme(L"midnight") == L"midnight");
    REQUIRE(NormalizeTheme(L"unknown") == L"paper");
    REQUIRE(NextThemeId(L"paper") == L"brutal");
    REQUIRE(NextThemeId(L"zen") == L"paper");
    REQUIRE(NextThemeId(L"unknown") == L"brutal");  // Unknown starts at paper.
}
