#include "webview_config_shared.h"

namespace pomodorolockcpp {
namespace webview_config {

std::wstring BuildWebViewConfigPoseJson() {
    std::wstring json = L"\"dumbbell\":{";
    json += L"\"backend\":" + Quoted(kDumbbellBackend);
    json += L",\"yoloBackend\":" + Quoted(kYoloBackendName);
    json += L",\"mediapipeBackend\":" + Quoted(kMediapipeBackendName);
    json += L",\"upAngle\":" + std::to_wstring(kDumbbellUpAngle);
    json += L",\"downAngle\":" + std::to_wstring(kDumbbellDownAngle);
    json += L",\"history\":" + std::to_wstring(kDumbbellHistory);
    json += L",\"confirmFrames\":" + std::to_wstring(kDumbbellConfirmFrames);
    json += L",\"minUpMs\":" + std::to_wstring(kDumbbellMinUpMs);
    json += L",\"minRepMs\":" + std::to_wstring(kDumbbellMinRepMs);
    json += L",\"lostFrames\":" + std::to_wstring(kDumbbellLostFrames);
    json += L",\"holdResults\":" + std::to_wstring(kDumbbellHoldResults);
    json += L",\"defaultTarget\":" + std::to_wstring(kWorkoutTargetReps);
    json += L",\"mediapipe\":{\"modelPath\":" + Quoted(kMediapipeModelPath);
    json += L",\"runtimePath\":" + Quoted(kMediapipeRuntimePath);
    json += L",\"wasmDir\":" + Quoted(kMediapipeWasmDir);
    json += L",\"runningMode\":" + Quoted(kMediapipeRunningMode);
    json += L",\"minVisibility\":" + std::to_wstring(kDumbbellMinVisibility);
    json += L",\"minDetectionConfidence\":" + std::to_wstring(kDumbbellMinDetectionConfidence);
    json += L",\"minTrackingConfidence\":" + std::to_wstring(kDumbbellMinTrackingConfidence);
    json += L",\"numPoses\":" + std::to_wstring(kDumbbellNumPoses);
    json += L",\"landmarkCount\":" + std::to_wstring(kDumbbellLandmarkCount);
    json += L",\"arms\":{\"left\":{\"shoulder\":11,\"elbow\":13,\"wrist\":15},"
            L"\"right\":{\"shoulder\":12,\"elbow\":14,\"wrist\":16}}}";
    json += L",\"mock\":{\"angleSwitchMs\":" + std::to_wstring(kDumbbellMockAngleSwitchMs);
    json += L",\"downAngle\":" + std::to_wstring(kDumbbellMockDownAngle);
    json += L",\"upAngle\":" + std::to_wstring(kDumbbellMockUpAngle);
    json += L",\"center\":" + std::to_wstring(kDumbbellMockCenter);
    json += L",\"shoulderY\":" + std::to_wstring(kDumbbellMockShoulderY);
    json += L",\"elbowY\":" + std::to_wstring(kDumbbellMockElbowY);
    json += L",\"reach\":" + std::to_wstring(kDumbbellMockReach);
    json += L",\"xOffset\":" + std::to_wstring(kDumbbellMockXOffset) + L"}";
    json += L",\"delegates\":[" + Quoted(kGpuDelegate) + L"," + Quoted(kCpuDelegate) + L"]}";

    json += L",\"yolo\":{\"modelPath\":" + Quoted(kYoloModelPath);
    json += L",\"ortScript\":" + Quoted(kOrtScript);
    json += L",\"ortWasmDir\":" + Quoted(kOrtWasmDir);
    json += L",\"workerScript\":" + Quoted(kYoloWorkerScript);
    json += L",\"workerStartTimeoutMs\":" + std::to_wstring(kYoloWorkerStartTimeoutMs);
    json += L",\"imgSize\":" + std::to_wstring(kYoloImgSize);
    json += L",\"confPerson\":" + std::to_wstring(kYoloConfPerson);
    json += L",\"confKp\":" + std::to_wstring(kYoloConfKp);
    json += L",\"minCutoff\":" + std::to_wstring(kYoloMinCutoff);
    json += L",\"derivativeCutoff\":" + std::to_wstring(kYoloDerivativeCutoff);
    json += L",\"beta\":" + std::to_wstring(kYoloBeta);
    json += L",\"keypointCount\":" + std::to_wstring(kYoloKeypointCount);
    json += L",\"maxThreads\":" + std::to_wstring(kYoloMaxThreads);
    json += L",\"minDeltaSeconds\":" + std::to_wstring(kYoloMinDeltaSeconds);
    json += L",\"pixelScale\":" + std::to_wstring(kYoloPixelScale);
    json += L",\"letterboxColor\":" + Quoted(kYoloLetterboxColor);
    json += L",\"graphOptimizationLevel\":" + Quoted(kYoloGraphOptimization);
    json += L",\"wasmProvider\":" + Quoted(kYoloWasmProvider);
    json += L",\"webGpuProvider\":" + Quoted(kYoloWebGpuProvider);
    json += L",\"lowPower\":" + Quoted(kYoloLowPower);
    json += L",\"highPerformance\":" + Quoted(kYoloHighPerformance);
    json += L",\"devices\":{\"cpu\":" + Quoted(kYoloDeviceCpu);
    json += L",\"cpuLerpEma\":" + Quoted(kYoloDeviceCpuLerpEma);
    json += L",\"igpu\":" + Quoted(kYoloDeviceIgpu);
    json += L",\"gpu\":" + Quoted(kYoloDeviceGpu) + L"}";
    json += L",\"labels\":{\"cpu\":" + Quoted(kYoloCpuLabel);
    json += L",\"cpuLerpEma\":" + Quoted(kYoloCpuLerpEmaLabel);
    json += L",\"wasmFallback\":" + Quoted(kYoloWasmFallbackLabel);
    json += L",\"igpu\":" + Quoted(kYoloIgpuLabel);
    json += L",\"gpu\":" + Quoted(kYoloGpuLabel) + L"}";
    json += L",\"integratedAdapterPattern\":" + Quoted(kYoloIntegratedPattern);
    json += L",\"arms\":{\"left\":[5,7,9],\"right\":[6,8,10]},\"shoulders\":[5,6],\"hips\":[11,12]}";
    return json;
}

}  // namespace webview_config
}  // namespace pomodorolockcpp
