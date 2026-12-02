#include "app.h"

#include <fstream>
#include <sstream>

namespace pomodorolockcpp {

namespace {
std::wstring ReadFileToWide(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) return {};
    std::ostringstream buffer;
    buffer << input.rdbuf();
    const std::string bytes = buffer.str();
    if (bytes.empty()) return {};
    const int size = MultiByteToWideChar(CP_UTF8, 0, bytes.data(),
                                         static_cast<int>(bytes.size()), nullptr, 0);
    if (size <= 0) return {};
    std::wstring out(static_cast<size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, bytes.data(), static_cast<int>(bytes.size()),
                        out.data(), size);
    return out;
}
}  // namespace

std::wstring BuildBootScript(const std::wstring& theme) {
    std::filesystem::path dir = g_webViewEnvironment.assetFolder;
    std::wstring script = ReadFileToWide(dir / L"boot_script.js");
    script += ReadFileToWide(dir / L"boot_script_events.js");
    if (script.empty()) {
        script = L"(function(){})();";
    }
    const std::pair<std::wstring, std::wstring> replacements[] = {
        {L"__APP_CONFIG__", BuildWebViewConfigJson()},
        {L"__THEME__", JsonEscape(theme)},
        {L"__DUMBBELL_MOCK__", BoolLiteral(EnvFlagEnabled(kDumbbellMockEnv))},
        {L"__SQUAT_MOCK__", BoolLiteral(EnvFlagEnabled(kSquatMockEnv))},
        {L"__ALPHABET_AUTO_DONE__", BoolLiteral(EnvFlagEnabled(kAlphabetAutoDoneEnv))},
        {L"__DUMBBELL_VIDEO__", JsLiteral(GetEnvironmentValue(kDumbbellVideoEnv))},
        {L"__CPU_LERP_EMA_REFERENCE__",
         BoolLiteral(!GetEnvironmentValue(kCpuLerpEmaReferenceOutEnv).empty())},
        {L"__EXIT_FALLBACK_MS__", std::to_wstring(kExitFallbackMs)},
        {L"__LOADING_SAFETY_MS__", std::to_wstring(kLoadingSafetyMs)},
    };
    for (const auto& [placeholder, value] : replacements) {
        const size_t pos = script.find(placeholder);
        if (pos != std::wstring::npos) script.replace(pos, placeholder.size(), value);
    }
    return script;
}
}  // namespace pomodorolockcpp
