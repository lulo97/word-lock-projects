#include "app.h"

namespace pomodorolockcpp {

void SaveSettings() {
    if (IsTestDataMode()) return;
    const std::filesystem::path path =
        std::filesystem::path(GetDataDirectory()) / kSettingsJsonFile;
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) return;
    std::wstring json = L"{\n";
    json += L"  \"englishWord\": " + std::wstring(BoolLiteral(g_settings.tasks.englishWord)) + L",\n";
    json += L"  \"multipleChoice\": " + std::wstring(BoolLiteral(g_settings.tasks.multipleChoice)) + L",\n";
    json += L"  \"japaneseWord\": " + std::wstring(BoolLiteral(g_settings.tasks.japaneseWord)) + L",\n";
    json += L"  \"dumbbellWorkout\": " + std::wstring(BoolLiteral(g_settings.tasks.dumbbellWorkout)) + L",\n";
    json += L"  \"japaneseAlphabet\": " + std::wstring(BoolLiteral(g_settings.tasks.japaneseAlphabet)) + L",\n";
    json += L"  \"squatWorkout\": " + std::wstring(BoolLiteral(g_settings.tasks.squatWorkout)) + L",\n";
    json += L"  \"masterVolume\": " + std::to_wstring(g_settings.masterVolume) + L",\n";
    json += L"  \"countdownSeconds\": " + std::to_wstring(g_settings.countdownSeconds) + L",\n";
    json += L"  \"chromeFreeze\": " + std::wstring(BoolLiteral(g_settings.chromeFreeze)) + L",\n";
    json += L"  \"autoStart\": " + std::wstring(BoolLiteral(g_settings.autoStart)) + L",\n";
    json += L"  \"autoTheme\": " + std::wstring(BoolLiteral(g_settings.autoTheme)) + L",\n";
    json += L"  \"theme\": \"" + JsonEscape(g_settings.theme) + L"\",\n";
    json += L"  \"yoloDevice\": \"" + JsonEscape(g_settings.yoloDevice) + L"\",\n";
    json += L"  \"isGPU\": " + std::wstring(BoolLiteral(g_settings.isGPU)) + L",\n";
    json += L"  \"gpuName\": \"" + JsonEscape(g_settings.gpuName) + L"\",\n";
    json += L"  \"ignoreWords\": { \"english\": " + JsonStringArray(g_settings.ignoreWords.english) +
            L", \"japanese\": " + JsonStringArray(g_settings.ignoreWords.japanese) +
            L", \"japaneseDrawUnit\": " + JsonStringArray(g_settings.ignoreWords.japaneseDrawUnit) + L" }\n}\n";
    const std::string bytes = WideToUtf8(json);
    file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

}  // namespace pomodorolockcpp
