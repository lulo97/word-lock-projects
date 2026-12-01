#include "app.h"

namespace pomodorolockcpp {

bool HandleContentMessage(const std::wstring& type, const std::wstring& message,
                          const ReplyFn& reply, int number) {
    if (type == L"word:getRandom") {
        reply(GetRandomEnglishWordJson());
    } else if (type == L"word:get") {
        reply(GetEnglishWordJson(number));
    } else if (type == L"db:info") {
        reply(GetDatabaseInfoJson());
    } else if (type == L"mcq:getRandom") {
        reply(GetRandomMcqJson());
    } else if (type == L"mcq:get") {
        reply(GetMcqJson(number));
    } else if (type == L"japanese:getRandom") {
        reply(GetRandomJapaneseWordJson());
    } else if (type == L"japanese:get") {
        reply(GetJapaneseWordJson(number));
    } else if (type == L"japaneseDrawUnit:getRandom") {
        std::wstring script;
        TryGetStringField(message, L"script", script);  // optional, defaults to hiragana
        reply(GetRandomJapaneseDrawUnitJson(script));
    } else if (type == L"japaneseDrawUnit:get") {
        reply(GetJapaneseDrawUnitJson(number));
    } else if (type == L"settings:get") {
        reply(BuildSettingsDataJson());
    } else if (type == L"settings:set") {
        ApplySettingsFromJson(message, false);
        reply(L"null");
    } else if (type == L"settings:confirm") {
        ApplySettingsFromJson(message, true);
        reply(L"null");
    } else if (type == L"settings:close") {
        BroadcastTheme(g_settings.theme);
        HideSettingsWindows();
    } else if (type == L"theme:get") {
        reply(JsLiteral(g_settings.theme));
    } else if (type == L"theme:list") {
        reply(BuildThemeListJson());
    } else if (type == L"theme:preview") {
        std::wstring theme;
        if (TryGetStringField(message, L"value", theme)) {
            BroadcastTheme(theme);
        }
    } else if (type == L"task:log") {
        std::wstring code, side;
        double ref = -1, choice = -1;
        TryGetStringField(message, L"task", code);
        TryGetStringField(message, L"side", side);
        TryGetNumberField(message, L"ref", ref);
        TryGetNumberField(message, L"choice", choice);
        TaskType task;
        if (ParseTaskCode(code, task)) {
            RecordTaskItem(task, static_cast<int>(ref), WideToUtf8(side),
                           static_cast<int>(choice));
        }
    } else if (type == L"report:daily") {
        double days = 7;
        TryGetNumberField(message, L"days", days);
        reply(GetDailyReportJson(std::clamp(static_cast<int>(days), 1, 365)));
    } else if (type == L"english-word-log:today") {
        reply(GetTodayEnglishWordLogJson());
    } else {
        return false;
    }
    return true;
}

}  // namespace pomodorolockcpp
