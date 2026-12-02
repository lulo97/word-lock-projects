#include "app.h"

namespace pomodorolockcpp {

void HandleAppMessage(const std::wstring& type, const std::wstring& message,
                      const ReplyFn& reply) {
    if (type == L"countdown:finished") {
        ShowMainWindow();
    } else if (type == L"gpu:info") {
        reply(GetGpuInfoJson());
    } else if (type == L"app:exitInfo") {
        CancelCloseRequest();
        RecordTaskSession(g_currentTask);
        AppendTestMessageLog(L"test:task-session-recorded");
        FinishCurrentTask();
    } else if (type == L"app:skipInfo") {
        if (ConsumeCloseRequest()) FinishCurrentTask();
    } else if (type == L"tts:speak") {
        std::wstring text;
        std::wstring lang;
        TryGetStringField(message, L"text", text);
        TryGetStringField(message, L"lang", lang);
        if (lang.empty()) {
            lang = L"en";
        }
        std::wstring wav;
        std::wstring error;
        if (SynthesizeTts(text, lang, wav, error)) {
            reply(L"{\"ok\":true,\"wav\":" + JsLiteral(wav) + L"}");
        } else {
            reply(L"{\"ok\":false,\"error\":" + JsLiteral(error) + L"}");
        }
    } else if (type == L"cpu-lerp-ema:reference") {
        std::wstring outPath = GetEnvironmentValue(kCpuLerpEmaReferenceOutEnv);
        std::wstring json;
        TryGetStringField(message, L"json", json);
        if (outPath.empty()) {
            reply(std::wstring(), L"Missing CPU_LERP_EMA_REFERENCE_OUT path");
        } else if (json.empty()) {
            reply(std::wstring(), L"Missing reference json");
        } else {
            const std::filesystem::path path(outPath);
            std::error_code ec;
            if (path.has_parent_path()) std::filesystem::create_directories(path.parent_path(), ec);
            std::ofstream output(path, std::ios::binary | std::ios::trunc);
            if (!output) {
                reply(std::wstring(), L"Failed to write reference json");
            } else {
                const std::string utf8 = WideToUtf8(json);
                output.write(utf8.data(), static_cast<std::streamsize>(utf8.size()));
                reply(L"{\"ok\":true}");
            }
        }
    } else if (type == L"cpu-lerp-ema:reference-debug" ||
               type == L"cpu-lerp-ema:reference-error" ||
               type == L"cpu-lerp-ema:reference-saved" ||
               type == L"cpu-lerp-ema:diag" ||
               type == L"cpu-lerp-ema:diag-raw-output") {
        std::wstring stage, detail;
        TryGetStringField(message, L"stage", stage);
        TryGetStringField(message, L"message", detail);
        if (detail.empty()) TryGetStringField(message, L"details", detail);
        if (!stage.empty() || !detail.empty()) {
            AppendTestMessageLog(type + L":" + stage + L":" + detail);
        }
        reply(L"{\"ok\":true}");
    } else if (type == L"shell:open") {
        std::wstring url;
        TryGetStringField(message, L"url", url);
        const bool http = url.size() >= 7 &&
                          _wcsnicmp(url.c_str(), L"http://", 7) == 0;
        const bool https = url.size() >= 8 &&
                           _wcsnicmp(url.c_str(), L"https://", 8) == 0;
        if (!http && !https) {
            reply(std::wstring(), L"Unsupported URL");
        } else {
            const HINSTANCE result = ShellExecuteW(
                nullptr, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            if (reinterpret_cast<INT_PTR>(result) <= 32) {
                reply(std::wstring(), L"Failed to open URL");
            } else {
                reply(L"{}");
            }
        }
    } else {
        reply(std::wstring(), L"Unknown host message: " + type);
    }
}

}  // namespace pomodorolockcpp
