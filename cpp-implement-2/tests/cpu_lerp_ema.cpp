#include <catch2/catch_test_macros.hpp>

#include <string>

#include "app.h"

using namespace pomodorolockcpp;

TEST_CASE("CPU Lerp EMA device id is accepted and never gated by GPU support",
          "[unit][normalize][cpu-lerp-ema]") {
    REQUIRE(NormalizeYoloDevice(L"cpu-lerp-ema") == L"cpu-lerp-ema");
    REQUIRE(NormalizeYoloDevice(L"CPU-LERP-EMA") == L"cpu-lerp-ema");

    const WorkoutDeviceCapabilities none{false, false};
    const WorkoutDeviceCapabilities igpuOnly{true, false};
    const WorkoutDeviceCapabilities gpuOnly{false, true};

    REQUIRE(NormalizeYoloDeviceForCapabilities(L"cpu-lerp-ema", none) ==
            L"cpu-lerp-ema");
    REQUIRE(NormalizeYoloDeviceForCapabilities(L"cpu-lerp-ema", igpuOnly) ==
            L"cpu-lerp-ema");
    REQUIRE(NormalizeYoloDeviceForCapabilities(L"cpu-lerp-ema", gpuOnly) ==
            L"cpu-lerp-ema");
}

TEST_CASE("CPU Lerp EMA keeps WebView compositing accelerated",
          "[unit][normalize][cpu-lerp-ema]") {
    const std::wstring arguments = BrowserArgumentsForDevice(L"cpu-lerp-ema");
    REQUIRE(arguments.empty());

    // Regular CPU mode still disables GPU use for the whole WebView.
    const std::wstring cpuArguments = BrowserArgumentsForDevice(L"cpu");
    REQUIRE(cpuArguments.find(L"--disable-gpu") != std::wstring::npos);
    REQUIRE(cpuArguments.find(L"--disable-gpu-compositing") !=
            std::wstring::npos);
}

TEST_CASE("WebView config uses the 320 nano pose model",
          "[unit][config][cpu-lerp-ema]") {
    const std::wstring json = BuildWebViewConfigJson();

    REQUIRE(json.find(L"\"modelPath\":\"yolo11n-pose-img-size-320.onnx\"") !=
            std::wstring::npos);
    REQUIRE(json.find(L"\"imgSize\":320") != std::wstring::npos);
    REQUIRE(json.find(L"\"workerScript\":\"workout/yolo-worker.js\"") !=
            std::wstring::npos);
}

TEST_CASE("WebView config exposes the CPU Lerp EMA setting and pose labels",
          "[unit][config][cpu-lerp-ema]") {
    const std::wstring json = BuildWebViewConfigJson();

    REQUIRE(json.find(L"\"deviceOrder\":[\"cpu\",\"cpu-lerp-ema\",\"igpu\",\"gpu\"]") !=
            std::wstring::npos);
    REQUIRE(json.find(L"\"cpu-lerp-ema\":\"CPU Lerp EMA\"") !=
            std::wstring::npos);
    REQUIRE(json.find(L"\"cpuLerpEma\":\"cpu-lerp-ema\"") !=
            std::wstring::npos);
    REQUIRE(json.find(L"\"cpuLerpEma\":\"CPU Lerp EMA\"") !=
            std::wstring::npos);
    REQUIRE(json.find(L"CPU Lerp EMA") != std::wstring::npos);
}
