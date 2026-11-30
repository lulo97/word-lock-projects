#include "webview_config_shared.h"

namespace pomodorolockcpp {
namespace webview_config {

std::wstring BuildWebViewConfigAppJson() {
    std::wstring json = L"\"app\":{";
    json += L"\"mockQuery\":" + Quoted(kMockQuery);
    json += L",\"completionExitMs\":" + std::to_wstring(kCompletionExitMs);
    json += L",\"correctAnswerDelayMs\":" + std::to_wstring(kCompletionExitMs);
    json += L",\"infoAutoSpeakMs\":" + std::to_wstring(kInfoAutoSpeakMs);
    json += L",\"gpuRefreshMs\":" + std::to_wstring(kGpuRefreshIntervalMs);
    json += L",\"taskLogDays\":" + std::to_wstring(kTaskLogDays);
    json += L"}";

    json += L",\"workout\":{";
    json += L"\"targetReps\":" + std::to_wstring(kWorkoutTargetReps);
    json += L",\"sides\":[\"left\",\"right\"]";
    json += L",\"segOn\":" + Quoted(kSegOn);
    json += L",\"segOff\":" + Quoted(kSegOff);
    json += L",\"mockVideoSize\":" + std::to_wstring(kMockVideoSize);
    json += L",\"mockReadyState\":" + std::to_wstring(kMockReadyState);
    json += L",\"mockClockStepMs\":" + std::to_wstring(kMockClockStepMs);
    json += L",\"overlay\":{";
    json += L"\"lineColorFallback\":" + Quoted(kAccentFallback);
    json += L",\"dotColor\":" + Quoted(kDotColor);
    json += L",\"lineWidth\":" + std::to_wstring(6);
    json += L",\"dotRadius\":" + std::to_wstring(8);
    json += L",\"outlineWidth\":" + std::to_wstring(3);
    json += L"}}";
    return json;
}

}  // namespace webview_config
}  // namespace pomodorolockcpp
