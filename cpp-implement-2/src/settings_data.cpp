#include "app.h"

namespace pomodorolockcpp {

std::wstring BuildSettingsDataJson() {
    const WorkoutDeviceCapabilities capabilities = GetDeviceCapabilities();
    const std::wstring device =
        NormalizeYoloDeviceForCapabilities(g_settings.yoloDevice, capabilities);
    std::wstring json = L"{";
    json += L"\"englishWord\":" + std::wstring(BoolLiteral(g_settings.tasks.englishWord));
    json += L",\"multipleChoice\":" + std::wstring(BoolLiteral(g_settings.tasks.multipleChoice));
    json += L",\"japaneseWord\":" + std::wstring(BoolLiteral(g_settings.tasks.japaneseWord));
    json += L",\"dumbbellWorkout\":" + std::wstring(BoolLiteral(g_settings.tasks.dumbbellWorkout));
    json += L",\"japaneseAlphabet\":" + std::wstring(BoolLiteral(g_settings.tasks.japaneseAlphabet));
    json += L",\"squatWorkout\":" + std::wstring(BoolLiteral(g_settings.tasks.squatWorkout));
    json += L",\"masterVolume\":" + std::to_wstring(g_settings.masterVolume);
    json += L",\"countdownSeconds\":" + std::to_wstring(g_settings.countdownSeconds);
    json += L",\"chromeFreeze\":" + std::wstring(BoolLiteral(g_settings.chromeFreeze));
    json += L",\"autoStart\":" + std::wstring(BoolLiteral(g_settings.autoStart));
    json += L",\"autoTheme\":" + std::wstring(BoolLiteral(g_settings.autoTheme));
    json += L",\"theme\":" + JsLiteral(g_settings.theme);
    json += L",\"yoloDevice\":" + JsLiteral(device);
    json += L",\"igpuAvailable\":" + std::wstring(BoolLiteral(capabilities.igpu));
    json += L",\"gpuAvailable\":" + std::wstring(BoolLiteral(capabilities.gpu));
    json += L",\"isGPU\":" + std::wstring(BoolLiteral(g_settings.isGPU));
    json += L",\"gpuName\":" + JsLiteral(g_settings.gpuName);
    json += L",\"caloriePerRep\":" + std::to_wstring(kCaloriePerRep);
    json += L",\"ignoreWords\":{\"english\":" + JsonStringArray(g_settings.ignoreWords.english) +
            L",\"japanese\":" + JsonStringArray(g_settings.ignoreWords.japanese) +
            L",\"japaneseDrawUnit\":" + JsonStringArray(g_settings.ignoreWords.japaneseDrawUnit) + L"}";
    json += L"}";
    return json;
}

std::wstring BuildThemeListJson() {
    std::wstring json = L"[";
    for (std::size_t i = 0; i < kThemeCount; ++i) {
        if (i != 0) {
            json += L",";
        }
        json += L"{\"id\":" + JsLiteral(kThemes[i].id) +
                L",\"name\":" + JsLiteral(kThemes[i].name) +
                L",\"description\":" + JsLiteral(kThemes[i].description) + L"}";
    }
    json += L"]";
    return json;
}

}  // namespace pomodorolockcpp
