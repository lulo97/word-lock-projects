#include "webview_config_shared.h"

namespace pomodorolockcpp {
namespace webview_config {

std::wstring BuildWebViewConfigFeatureJson() {
    std::wstring json = L"\"calorie\":{\"durationMs\":" + std::to_wstring(kCalorieDurationMs);
    json += L",\"kcalPerRep\":" + std::to_wstring(kCaloriePerRep);
    json += L",\"cleanupGraceMs\":" + std::to_wstring(kCalorieCleanupGraceMs);
    json += L",\"fallbackWidth\":" + std::to_wstring(kCalorieFallbackWidth);
    json += L",\"fallbackHeight\":" + std::to_wstring(kCalorieFallbackHeight);
    json += L",\"positionStart\":" + std::to_wstring(kCaloriePositionStart);
    json += L",\"positionRange\":" + std::to_wstring(kCaloriePositionRange);
    json += L",\"roundFactor\":" + std::to_wstring(kCalorieRoundFactor);
    json += L",\"decimalPlaces\":" + std::to_wstring(kCalorieDecimalPlaces) + L"}";

    json += L",\"japaneseDrawUnit\":{\"box\":" + std::to_wstring(kJapaneseDrawUnitBox);
    json += L",\"sampleCount\":" + std::to_wstring(kJapaneseDrawUnitSampleCount);
    json += L",\"gate\":" + std::to_wstring(kJapaneseDrawUnitGate);
    json += L",\"dMax\":" + std::to_wstring(kJapaneseDrawUnitDMax);
    json += L",\"passScore\":" + std::to_wstring(kJapaneseDrawUnitPassScore);
    json += L",\"svgNamespace\":" + Quoted(kSvgNamespace);
    json += L",\"maskResolution\":" + std::to_wstring(kJapaneseDrawUnitMaskResolution);
    json += L",\"thinWidth\":" + std::to_wstring(kJapaneseDrawUnitThinWidth);
    json += L",\"thickWidth\":" + std::to_wstring(kJapaneseDrawUnitThickWidth);
    json += L",\"strokeWeight\":" + std::to_wstring(kJapaneseDrawUnitStrokeWeight);
    json += L",\"shapeWeight\":" + std::to_wstring(kJapaneseDrawUnitShapeWeight);
    json += L",\"smoothMinSamples\":" + std::to_wstring(kJapaneseDrawUnitSmoothMinSamples);
    json += L",\"smoothMaxSamples\":" + std::to_wstring(kJapaneseDrawUnitSmoothMaxSamples);
    json += L",\"chaikinIterations\":" + std::to_wstring(kJapaneseDrawUnitChaikinIterations);
    json += L",\"rejectMs\":" + std::to_wstring(kJapaneseDrawUnitRejectMs);
    json += L",\"penWidth\":" + std::to_wstring(kJapaneseDrawUnitPenWidth);
    json += L",\"ghostWidth\":" + std::to_wstring(kJapaneseDrawUnitGhostWidth);
    json += L",\"filter\":" + std::to_wstring(kJapaneseDrawUnitFilter);
    json += L",\"minStep\":" + std::to_wstring(kJapaneseDrawUnitMinStep);
    json += L",\"guideAlphaNext\":" + std::to_wstring(kJapaneseDrawUnitGuideAlphaNext);
    json += L",\"guideAlphaIdle\":" + std::to_wstring(kJapaneseDrawUnitGuideAlphaIdle);
    json += L",\"badgeOffset\":" + std::to_wstring(kJapaneseDrawUnitBadgeOffset);
    json += L",\"badgeRadius\":" + std::to_wstring(kJapaneseDrawUnitBadgeRadius);
    json += L",\"badgeTextDy\":" + std::to_wstring(kJapaneseDrawUnitBadgeTextDy);
    json += L",\"guideSampleCount\":" + std::to_wstring(kJapaneseDrawUnitGuideSampleCount);
    json += L",\"badgeFont\":" + Quoted(kJapaneseDrawUnitBadgeFont);
    json += L",\"paletteFallbacks\":{\"ink\":\"#111\",\"muted\":\"#888\","
            L"\"accent\":\"#2563eb\",\"ok\":\"#16a34a\",\"bad\":\"#dc2626\","
            L"\"surface\":\"#fff\",\"font\":\"sans-serif\"}}";

    json += L",\"chat\":{\"base\":" + Quoted(kChatBase);
    json += L",\"healthPath\":" + Quoted(kChatHealthPath);
    json += L",\"modelsPath\":" + Quoted(kChatModelsPath);
    json += L",\"completionsPath\":" + Quoted(kChatCompletionsPath);
    json += L",\"maxTurns\":" + std::to_wstring(kChatMaxTurns);
    json += L",\"minWidth\":" + std::to_wstring(kChatMinWidth);
    json += L",\"maxWidthRatio\":" + std::to_wstring(kChatMaxWidthRatio);
    json += L",\"defaultWidth\":" + std::to_wstring(kChatDefaultWidth);
    json += L",\"timeoutMs\":" + std::to_wstring(kChatTimeoutMs);
    json += L",\"slowDelayMs\":" + std::to_wstring(kChatSlowDelayMs);
    json += L",\"thinkingMs\":" + std::to_wstring(kChatThinkingMs);
    json += L",\"copyResetMs\":" + std::to_wstring(kChatCopyResetMs);
    json += L",\"statusOk\":" + Quoted(kChatStatusOk) + L"}";

    json += L",\"mcq\":{\"copyStatusMs\":" + std::to_wstring(kMcqCopyStatusMs);
    json += L",\"navigationMs\":" + std::to_wstring(kMcqNavigationMs);
    json += L",\"chatPrompt\":" + Quoted(kMcqChatPrompt) + L"}";

    json += L",\"taskLog\":{\"days\":" + std::to_wstring(kTaskLogDays);
    json += L",\"locale\":" + Quoted(kTaskLogLocale);
    json += L",\"dateLength\":" + std::to_wstring(kTaskLogDateLength);
    json += L",\"chartHeightPx\":" + std::to_wstring(kTaskLogChartHeight);
    json += L",\"tasks\":{\"english\":[\"English word\",\"word\"],"
            L"\"japanese\":[\"Japanese word\",\"word\"],"
            L"\"alphabet\":[\"Japanese draw\",\"char\"],"
            L"\"mcq\":[\"Multiple choice\",\"question\"],"
            L"\"squat\":[\"Squat\",\"rep\"],\"dumbbell\":[\"Dumbbell\",\"rep\"]}}";
    return json;
}

}  // namespace webview_config
}  // namespace pomodorolockcpp
