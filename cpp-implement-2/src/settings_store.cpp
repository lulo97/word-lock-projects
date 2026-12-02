#include "app.h"

namespace pomodorolockcpp {

void LoadSettings() {
    g_settings = AppSettings{};
    if (IsTestDataMode()) {
        g_settings.chromeFreeze = EnvFlagEnabled(kTestChromeFreezeEnv);
        g_settings.autoTheme = EnvFlagEnabled(kTestAutoThemeEnv);
        const std::wstring seconds = GetEnvironmentValue(kTestCountdownSecondsEnv);
        if (!seconds.empty()) {
            try { g_settings.countdownSeconds = NormalizeCountdownSeconds(std::stod(seconds)); }
            catch (...) { /* keep the default */ }
        }
        const std::wstring testYolo = GetEnvironmentValue(kTestYoloDeviceEnv);
        if (!testYolo.empty()) {
            g_settings.yoloDevice = NormalizeYoloDevice(testYolo);
        }
        g_settings.isGPU = IsGPU();
        g_settings.gpuName = GetGpuName();
        g_settings.yoloDevice = EffectiveYoloDevice();
        return;
    }

    const std::filesystem::path path =
        std::filesystem::path(GetDataDirectory()) / kSettingsJsonFile;
    std::ifstream file(path, std::ios::binary);
    const std::string bytes((std::istreambuf_iterator<char>(file)),
                            std::istreambuf_iterator<char>());
    std::wstring json = Utf8ToWide(bytes);

    const bool hasGpuSetting = json.find(L"\"isGPU\":") != std::wstring::npos;
    const bool hasNameSetting = TryGetStringField(json, L"gpuName", g_settings.gpuName);
    g_settings.isGPU = TryGetBoolField(json, L"isGPU", false);
    if (hasGpuSetting) SetGpuAvailability(g_settings.isGPU);
    if (hasNameSetting) SetGpuName(g_settings.gpuName);

    double number = 0.0;
    g_settings.tasks.englishWord = TryGetBoolField(json, L"englishWord", kDefaultEnglishTask);
    g_settings.tasks.multipleChoice = TryGetBoolField(json, L"multipleChoice", kDefaultMcqTask);
    g_settings.tasks.japaneseWord = TryGetBoolField(json, L"japaneseWord", kDefaultJapaneseTask);
    g_settings.tasks.dumbbellWorkout = TryGetBoolField(json, L"dumbbellWorkout", kDefaultDumbbellTask);
    g_settings.tasks.japaneseAlphabet = TryGetBoolField(json, L"japaneseAlphabet", kDefaultAlphabetTask);
    g_settings.tasks.squatWorkout = TryGetBoolField(json, L"squatWorkout", kDefaultSquatTask);
    if (TryGetNumberField(json, L"countdownSeconds", number)) g_settings.countdownSeconds = NormalizeCountdownSeconds(number);
    if (TryGetNumberField(json, L"masterVolume", number)) g_settings.masterVolume = NormalizeVolume(number);
    g_settings.chromeFreeze = TryGetBoolField(json, L"chromeFreeze", kDefaultChromeFreeze);
    g_settings.autoStart = TryGetBoolField(json, L"autoStart", kDefaultAutoStart);
    g_settings.autoTheme = TryGetBoolField(json, L"autoTheme", kDefaultAutoTheme);
    std::wstring theme, yoloDevice;
    if (TryGetStringField(json, L"theme", theme)) g_settings.theme = NormalizeTheme(theme);
    if (TryGetStringField(json, L"yoloDevice", yoloDevice)) g_settings.yoloDevice = yoloDevice;

    std::vector<std::wstring> words;
    if (TryGetStringArrayField(json, L"english", words)) g_settings.ignoreWords.english = words;
    if (TryGetStringArrayField(json, L"japanese", words)) g_settings.ignoreWords.japanese = words;
    if (TryGetStringArrayField(json, L"japaneseDrawUnit", words)) {
        g_settings.ignoreWords.japaneseDrawUnit = words;
    } else if (TryGetStringArrayField(json, L"kana", words)) {
        g_settings.ignoreWords.japaneseDrawUnit = words;  // backward compat
    }

    g_settings.yoloDevice = EffectiveYoloDevice();
    if (!hasGpuSetting || !hasNameSetting) {
        g_settings.isGPU = IsGPU();  // Probe once, then persist for later launches.
        g_settings.gpuName = GetGpuName();
        SaveSettings();
    }
}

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
    json += L"  \"ignoreWords\": {\n";
    json += L"    \"english\": " + JsonStringArray(g_settings.ignoreWords.english) + L",\n";
    json += L"    \"japanese\": " + JsonStringArray(g_settings.ignoreWords.japanese) + L",\n";
    json += L"    \"japaneseDrawUnit\": " + JsonStringArray(g_settings.ignoreWords.japaneseDrawUnit) + L"\n";
    json += L"  }\n}\n";
    const std::string bytes = WideToUtf8(json);
    file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

}  // namespace pomodorolockcpp
