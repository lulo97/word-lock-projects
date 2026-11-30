#include "app.h"

namespace pomodorolockcpp {

void HandleAppMessage(const std::wstring& type, const std::wstring& message,
                      const ReplyFn& reply) {
    if (type == L"countdown:finished") {
        ShowMainWindow();
    } else if (type == L"gpu:info") {
        reply(GetGpuInfoJson());
    } else if (type == L"app:exitInfo") {
        RecordTaskSession(g_currentTask);
        FinishCurrentTask();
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
