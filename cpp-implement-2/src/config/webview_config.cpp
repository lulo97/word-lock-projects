#include "webview_config_shared.h"

namespace pomodorolockcpp {

std::wstring BuildWebViewConfigJson() {
    using namespace webview_config;
    std::wstring json = L"{";
    json += BuildWebViewConfigAppJson();
    json += L"," + BuildWebViewConfigWorkoutJson();
    json += L"," + BuildWebViewConfigPoseJson();
    json += L"," + BuildWebViewConfigFeatureJson();
    json += L"," + BuildWebViewConfigUiJson();
    json += L"}";
    return json;
}

}  // namespace pomodorolockcpp
