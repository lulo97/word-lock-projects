#include "webview_config_shared.h"

namespace pomodorolockcpp {
namespace webview_config {

std::wstring BuildWebViewConfigWorkoutJson() {
    std::wstring json = L"\"squat\":{";
    json += L"\"countMethod\":" + Quoted(kSquatCountMethod);
    json += L",\"twoPointMethod\":" + Quoted(kSquatCountMethod);
    json += L",\"fourPointMethod\":" + Quoted(kFourPointMethod);
    json += L",\"kpConfidence\":" + std::to_wstring(kSquatKpConfidence);
    json += L",\"calibrationFrames\":" + std::to_wstring(kSquatCalibrationFrames);
    json += L",\"minCalibrationSamples\":" + std::to_wstring(kSquatMinCalibrationSamples);
    json += L",\"calibrationVisibilityRatio\":" + std::to_wstring(kSquatCalibrationVisibilityRatio);
    json += L",\"fourPointMinKeypoints\":" + std::to_wstring(kSquatFourPointMinKeypoints);
    json += L",\"twoPointMinKeypoints\":" + std::to_wstring(kSquatTwoPointMinKeypoints);
    json += L",\"downThreshold\":" + std::to_wstring(kSquatDownThreshold);
    json += L",\"upThreshold\":" + std::to_wstring(kSquatUpThreshold);
    json += L",\"downLine\":" + std::to_wstring(kSquatDownLine);
    json += L",\"upLine\":" + std::to_wstring(kSquatUpLine);
    json += L",\"holdMs\":" + std::to_wstring(kSquatHoldMs);
    json += L",\"minRepMs\":" + std::to_wstring(kSquatMinRepMs);
    json += L",\"historySize\":" + std::to_wstring(kSquatHistorySize);
    json += L",\"countdownMs\":" + std::to_wstring(kSquatCountdownMs);
    json += L",\"overlay\":{\"accentFallback\":" + Quoted(kAccentFallback);
    json += L",\"dotColor\":" + Quoted(kDotColor);
    json += L",\"boneLineWidth\":5,\"boneDotRadius\":7,\"boneOutlineWidth\":3";
    json += L",\"shoulderLineWidth\":6,\"shoulderDotRadius\":8,\"lineDash\":[12,8]";
    json += L",\"downColor\":" + Quoted(kDownColor);
    json += L",\"upColor\":" + Quoted(kAccentFallback);
    json += L",\"pendingColor\":" + Quoted(kPendingColor);
    json += L",\"labelFont\":" + Quoted(kLabelFont);
    json += L",\"labelInsetX\":10,\"labelOffsetY\":6}";
    json += L",\"mock\":{\"standFrames\":" + std::to_wstring(kSquatMockStandFrames);
    json += L",\"phaseFrames\":" + std::to_wstring(kSquatMockPhaseFrames);
    json += L",\"twoPointDownOffset\":" + std::to_wstring(kSquatMockTwoPointDownOffset);
    json += L",\"fourPointDownOffset\":" + std::to_wstring(kSquatMockFourPointDownOffset);
    json += L",\"confidence\":" + std::to_wstring(kSquatMockPointConfidence);
    json += L",\"center\":" + std::to_wstring(kSquatMockCenter);
    json += L",\"shoulderX\":[" + std::to_wstring(kSquatMockShoulderXLeft) + L",";
    json += std::to_wstring(kSquatMockShoulderXRight) + L"]";
    json += L",\"shoulderY\":" + std::to_wstring(kSquatMockShoulderY);
    json += L",\"hipX\":[" + std::to_wstring(kSquatMockHipXLeft) + L"," + std::to_wstring(kSquatMockHipXRight) + L"]";
    json += L",\"hipY\":" + std::to_wstring(kSquatMockHipY);
    json += L",\"keypointCount\":" + std::to_wstring(kSquatMockKeypointCount) + L"}";
    json += L"}";
    return json;
}

}  // namespace webview_config
}  // namespace pomodorolockcpp
