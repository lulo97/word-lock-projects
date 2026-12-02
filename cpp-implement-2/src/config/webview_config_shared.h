#pragma once

#include "config.h"

#include "app.h"

#include <string>

namespace pomodorolockcpp {
namespace webview_config {

inline std::wstring Quoted(const wchar_t* value) {
    return L"\"" + JsonEscape(value) + L"\"";
}

inline std::wstring Quoted(const std::wstring& value) {
    return L"\"" + JsonEscape(value) + L"\"";
}

constexpr int kMockVideoSize = 640;
constexpr int kMockReadyState = 4;
constexpr int kMockClockStepMs = 50;
constexpr int kCompletionExitMs = 300;
constexpr int kInfoAutoSpeakMs = 200;

inline const wchar_t kSegOn[] = L"ui-seg is-on";
inline const wchar_t kSegOff[] = L"ui-seg";
inline const wchar_t kMockQuery[] = L"mock=1";
inline const wchar_t kAccentFallback[] = L"#22c55e";
inline const wchar_t kDotColor[] = L"#ffffff";
inline const wchar_t kDownColor[] = L"#ef4444";
inline const wchar_t kPendingColor[] = L"#f59e0b";
inline const wchar_t kLabelFont[] = L"bold 14px sans-serif";

constexpr int kSquatCalibrationFrames = 30;
constexpr double kSquatKpConfidence = 0.4;
constexpr double kSquatDownThreshold = 0.045;
constexpr double kSquatUpThreshold = 0.020;
constexpr double kSquatDownLine = 0.55;
constexpr double kSquatUpLine = 0.45;
constexpr int kSquatHoldMs = 180;
constexpr int kSquatMinRepMs = 700;
constexpr int kSquatHistorySize = 5;
constexpr int kSquatMinCalibrationSamples = 10;
constexpr double kSquatCalibrationVisibilityRatio = 0.6;
constexpr int kSquatFourPointMinKeypoints = 13;
constexpr int kSquatTwoPointMinKeypoints = 7;
constexpr int kSquatCountdownMs = 3000;
inline const wchar_t kSquatCountMethod[] = L"two-points";
inline const wchar_t kFourPointMethod[] = L"four-points";

constexpr int kSquatMockStandFrames = 30;
constexpr int kSquatMockPhaseFrames = 12;
constexpr double kSquatMockTwoPointDownOffset = 0.30;
constexpr double kSquatMockFourPointDownOffset = 0.10;
constexpr double kSquatMockPointConfidence = 0.9;
constexpr double kSquatMockCenter = 0.5;
constexpr double kSquatMockShoulderXLeft = 0.45;
constexpr double kSquatMockShoulderXRight = 0.55;
constexpr double kSquatMockShoulderY = 0.30;
constexpr double kSquatMockHipXLeft = 0.46;
constexpr double kSquatMockHipXRight = 0.54;
constexpr double kSquatMockHipY = 0.50;
constexpr int kSquatMockKeypointCount = 17;

// Match python-cpu-lerp-ema-dumbbell-reference-code/process_video.py
constexpr int kDumbbellUpAngle = 60;
constexpr int kDumbbellDownAngle = 150;
constexpr int kDumbbellHistory = 5;
constexpr int kDumbbellConfirmFrames = 3;
constexpr int kDumbbellMinUpMs = 300;
constexpr int kDumbbellMinRepMs = 800;
constexpr int kDumbbellLostFrames = 10;
constexpr int kDumbbellHoldResults = 2;
inline const wchar_t kDumbbellBackend[] = L"yolo";
inline const wchar_t kYoloBackendName[] = L"yolo";
inline const wchar_t kMediapipeBackendName[] = L"mediapipe";
inline const wchar_t kMediapipeModelPath[] = L"pose_landmarker_heavy.task";
inline const wchar_t kMediapipeRuntimePath[] = L"./mediapipe/vision_bundle.mjs";
inline const wchar_t kMediapipeWasmDir[] = L"mediapipe/wasm";
inline const wchar_t kMediapipeRunningMode[] = L"VIDEO";
constexpr double kDumbbellMinVisibility = 0.6;
constexpr double kDumbbellMinDetectionConfidence = 0.5;
constexpr double kDumbbellMinTrackingConfidence = 0.5;
constexpr int kDumbbellNumPoses = 1;
constexpr int kDumbbellLandmarkCount = 33;
constexpr int kDumbbellMockAngleSwitchMs = 450;
constexpr int kDumbbellMockDownAngle = 170;
constexpr int kDumbbellMockUpAngle = 30;
constexpr double kDumbbellMockCenter = 0.5;
constexpr double kDumbbellMockShoulderY = 0.32;
constexpr double kDumbbellMockElbowY = 0.52;
constexpr double kDumbbellMockReach = 0.2;
constexpr double kDumbbellMockXOffset = 0.08;
inline const wchar_t kCpuDelegate[] = L"CPU";
inline const wchar_t kGpuDelegate[] = L"GPU";

inline const wchar_t kYoloModelPath[] = L"yolo11n-pose-img-size-320.onnx";
inline const wchar_t kOrtScript[] = L"onnxruntime/ort.webgpu.min.js";
inline const wchar_t kOrtWasmDir[] = L"onnxruntime/";
inline const wchar_t kYoloWorkerScript[] = L"workout/yolo-worker.js";
constexpr int kYoloWorkerStartTimeoutMs = 15000;
constexpr int kYoloImgSize = 320;
constexpr double kYoloConfPerson = 0.3;
constexpr double kYoloConfKp = 0.4;
constexpr double kYoloMinCutoff = 1.0;
constexpr double kYoloDerivativeCutoff = 1.0;
constexpr double kYoloBeta = 0.02;
constexpr int kYoloKeypointCount = 17;
constexpr int kYoloMaxThreads = 4;
constexpr double kYoloMinDeltaSeconds = 0.001;
constexpr double kYoloPixelScale = 255.0;
inline const wchar_t kYoloLetterboxColor[] = L"rgb(114,114,114)";
inline const wchar_t kYoloGraphOptimization[] = L"all";
inline const wchar_t kYoloWasmProvider[] = L"wasm";
inline const wchar_t kYoloWebGpuProvider[] = L"webgpu";
inline const wchar_t kYoloLowPower[] = L"low-power";
inline const wchar_t kYoloHighPerformance[] = L"high-performance";
inline const wchar_t kYoloDeviceCpu[] = L"cpu";
inline const wchar_t kYoloDeviceCpuLerpEma[] = L"cpu-lerp-ema";
inline const wchar_t kYoloDeviceIgpu[] = L"igpu";
inline const wchar_t kYoloDeviceGpu[] = L"gpu";
inline const wchar_t kYoloCpuLabel[] = L"CPU (WASM)";
inline const wchar_t kYoloCpuLerpEmaLabel[] = L"CPU Lerp EMA";
inline const wchar_t kYoloWasmFallbackLabel[] = L"CPU (wasm fallback)";
inline const wchar_t kYoloIgpuLabel[] = L"iGPU (WebGPU)";
inline const wchar_t kYoloGpuLabel[] = L"GPU";
inline const wchar_t kYoloIntegratedPattern[] = L"intel|amd|radeon|vega|iris|uhd";

constexpr int kCalorieDurationMs = 800;
constexpr int kCalorieCleanupGraceMs = 60;
constexpr int kCalorieFallbackWidth = 640;
constexpr int kCalorieFallbackHeight = 480;
constexpr double kCaloriePositionStart = 0.33;
constexpr double kCaloriePositionRange = 0.34;
constexpr int kCalorieRoundFactor = 10;
constexpr int kCalorieDecimalPlaces = 1;

constexpr int kJapaneseDrawUnitBox = 109;
constexpr int kJapaneseDrawUnitSampleCount = 32;
constexpr double kJapaneseDrawUnitGate = 0.12;
constexpr double kJapaneseDrawUnitDMax = 0.20;
constexpr int kJapaneseDrawUnitPassScore = 70;
inline const wchar_t kSvgNamespace[] = L"http://www.w3.org/2000/svg";
constexpr int kJapaneseDrawUnitMaskResolution = 128;
constexpr int kJapaneseDrawUnitThinWidth = 3;
constexpr int kJapaneseDrawUnitThickWidth = 9;
constexpr double kJapaneseDrawUnitStrokeWeight = 0.7;
constexpr int kJapaneseDrawUnitShapeWeight = 30;
constexpr int kJapaneseDrawUnitSmoothMinSamples = 8;
constexpr int kJapaneseDrawUnitSmoothMaxSamples = 120;
constexpr int kJapaneseDrawUnitChaikinIterations = 2;
constexpr int kJapaneseDrawUnitRejectMs = 450;
constexpr double kJapaneseDrawUnitPenWidth = 1.7;
constexpr double kJapaneseDrawUnitGhostWidth = 3.6;
constexpr double kJapaneseDrawUnitFilter = 0.5;
constexpr double kJapaneseDrawUnitMinStep = 0.3;
constexpr double kJapaneseDrawUnitGuideAlphaNext = 0.5;
constexpr double kJapaneseDrawUnitGuideAlphaIdle = 0.2;
constexpr double kJapaneseDrawUnitBadgeOffset = 3.4;
constexpr double kJapaneseDrawUnitBadgeRadius = 2.7;
constexpr double kJapaneseDrawUnitBadgeTextDy = 0.2;
constexpr int kJapaneseDrawUnitGuideSampleCount = 100;
inline const wchar_t kJapaneseDrawUnitBadgeFont[] = L"700 3.5px ";

inline const wchar_t kChatBase[] = L"http://127.0.0.1:8080";
inline const wchar_t kChatHealthPath[] = L"/health";
inline const wchar_t kChatModelsPath[] = L"/v1/models";
inline const wchar_t kChatCompletionsPath[] = L"/v1/chat/completions";
constexpr int kChatMaxTurns = 10;
constexpr int kChatMinWidth = 280;
constexpr double kChatMaxWidthRatio = 0.7;
constexpr int kChatDefaultWidth = 360;
constexpr int kChatTimeoutMs = 1500;
constexpr int kChatSlowDelayMs = 500;
constexpr int kChatThinkingMs = 400;
constexpr int kChatCopyResetMs = 1200;
inline const wchar_t kChatStatusOk[] = L"ok";

constexpr int kMcqCopyStatusMs = 1800;
constexpr int kMcqNavigationMs = 400;
inline const wchar_t kMcqChatPrompt[] =
    L"You are a tutor helping a learner understand a multiple-choice question. "
    L"Be concise. Reply in the language the learner writes in. "
    L"Do not reveal the correct answer.\n";

constexpr int kTaskLogDateLength = 8;
constexpr int kTaskLogChartHeight = 110;
inline const wchar_t kTaskLogLocale[] = L"en-GB";

inline const wchar_t kTtsStatusId[] = L"tts-status";
inline const wchar_t kTtsDefaultError[] = L"Speech could not be played.";
inline const wchar_t kTtsSpeakLabel[] = L"Speak";
inline const wchar_t kTtsButtonClass[] = L"ui-btn ui-btn--sm";
inline const wchar_t kTtsAudioPrefix[] = L"data:audio/wav;base64,";
constexpr int kTtsAnimationMs = 300;

inline const wchar_t kDefaultLanguage[] = L"english";
inline const wchar_t kHintEnglish[] =
    L"Comma-separated words only, e.g. abc, xyz, 123";
inline const wchar_t kHintJapanese[] =
    L"Comma-separated kanji, hiragana or katakana only, e.g. "
    L"\u3053\u3093\u306b\u3061\u306f, \u30b3\u30f3\u30cb\u30c1\u30cf, "
    L"\u4eca\u65e5\u306f";
inline const wchar_t kHintJapaneseDrawUnit[] =
    L"Comma-separated single hiragana characters only, e.g. "
    L"\u3042, \u3044, \u3046";

std::wstring BuildWebViewConfigAppJson();
std::wstring BuildWebViewConfigWorkoutJson();
std::wstring BuildWebViewConfigPoseJson();
std::wstring BuildWebViewConfigFeatureJson();
std::wstring BuildWebViewConfigUiJson();

}  // namespace webview_config
}  // namespace pomodorolockcpp
