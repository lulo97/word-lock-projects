#include "config.h"

#include <iterator>

namespace pomodorolockcpp {

// Settings and database files.
const wchar_t kSettingsJsonFile[] = L"settings.json";
const wchar_t kDatabaseFile[] = L"pomodoro_lock_cpp.db";
const char kInMemoryDatabase[] = ":memory:";

// WebView asset pages.
const wchar_t kSettingsHtml[] = L"settings.html";
const wchar_t kIgnoreWordsHtml[] = L"ignoreWords.html";
const wchar_t kTaskLogHtml[] = L"taskLog.html";
const wchar_t kEnglishWordLogHtml[] = L"englishWordLog.html";
const wchar_t kDumbbellHtml[] = L"dumbbell.html";
const wchar_t kSquatHtml[] = L"squat.html";
const wchar_t kAlphabetHtml[] = L"alphabet.html";
const wchar_t kEnglishHtml[] = L"english.html";
const wchar_t kJapaneseHtml[] = L"japanese.html";
const wchar_t kMcqHtml[] = L"mcq.html";
const wchar_t kInfoPageSuffix[] = L"Info.html";
const wchar_t kResultPageSuffix[] = L"Result.html";

// App URI scheme.
const wchar_t kAppUriPrefix[] = L"https://app/";
const std::size_t kAppUriPrefixLength = std::size(kAppUriPrefix) - 1;
const wchar_t kAppResourceFilter[] = L"https://app/*";

}  // namespace pomodorolockcpp
