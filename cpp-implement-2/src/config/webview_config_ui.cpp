#include "webview_config_shared.h"

namespace pomodorolockcpp {
namespace webview_config {

std::wstring BuildWebViewConfigUiJson() {
    std::wstring json = L"\"tts\":{\"statusId\":" + Quoted(kTtsStatusId);
    json += L",\"defaultError\":" + Quoted(kTtsDefaultError);
    json += L",\"speakLabel\":" + Quoted(kTtsSpeakLabel);
    json += L",\"buttonClass\":" + Quoted(kTtsButtonClass);
    json += L",\"audioPrefix\":" + Quoted(kTtsAudioPrefix);
    json += L",\"animationMs\":" + std::to_wstring(kTtsAnimationMs);
    json += L",\"animationSteps\":[\"Speak.\",\"Speak..\",\"Speak...\"]}";

    json += L",\"settings\":{\"defaultTheme\":" + Quoted(kDefaultThemeId);
    json += L",\"defaultDevice\":" + Quoted(kDefaultYoloDevice);
    json += L",\"deviceOrder\":[" + Quoted(kYoloDeviceCpu) + L"," + Quoted(kYoloDeviceCpuLerpEma) + L"," + Quoted(kYoloDeviceIgpu) + L"," + Quoted(kYoloDeviceGpu) + L"]";
    json += L",\"deviceLabels\":{\"cpu\":" + Quoted(kCpuDelegate) + L",\"cpu-lerp-ema\":" + Quoted(kYoloCpuLerpEmaLabel) + L",\"igpu\":\"iGPU\",\"gpu\":" + Quoted(kGpuDelegate) + L"}";
    json += L",\"deviceHintPrefix\":\"CPU (WASM), CPU Lerp EMA, iGPU (integrated), or GPU (NVIDIA\"";
    json += L",\"deviceHintSuffix\":\")\"";
    json += L",\"checkboxIds\":[" + Quoted(L"englishWord") + L"," + Quoted(L"multipleChoice") + L"," + Quoted(L"japaneseWord") + L"," + Quoted(L"dumbbellWorkout") + L"," + Quoted(L"squatWorkout") + L"," + Quoted(L"japaneseAlphabet") + L"," + Quoted(L"chromeFreeze") + L"," + Quoted(L"autoStart") + L"," + Quoted(L"autoTheme") + L"]";
    json += L",\"taskCheckboxIds\":[" + Quoted(L"englishWord") + L"," + Quoted(L"multipleChoice") + L"," + Quoted(L"japaneseWord") + L"," + Quoted(L"dumbbellWorkout") + L"," + Quoted(L"squatWorkout") + L"," + Quoted(L"japaneseAlphabet") + L"]}";

    json += L",\"ignoreWords\":{\"defaultLanguage\":" + Quoted(kDefaultLanguage);
    json += L",\"languages\":[" + Quoted(kDefaultLanguage) + L"," + Quoted(L"japanese") + L"," + Quoted(L"japaneseDrawUnit") + L"]";
    json += L",\"hints\":{\"english\":" + Quoted(kHintEnglish) + L",\"japanese\":" + Quoted(kHintJapanese) + L",\"japaneseDrawUnit\":" + Quoted(kHintJapaneseDrawUnit) + L"}}";
    return json;
}

}  // namespace webview_config
}  // namespace pomodorolockcpp
