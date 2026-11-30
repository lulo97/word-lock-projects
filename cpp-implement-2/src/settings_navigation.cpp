#include "app.h"

namespace pomodorolockcpp {

void StartSettingsNavigation(ComPtr<ICoreWebView2>& webView) {
    if (g_settingsNavigationStarted || !webView || !g_webViewController) {
        return;
    }
    g_settingsNavigationStarted = true;
    InstallTestDomDump(webView.Get(), kSettingsHtml);
    InstallInitialNavigationVisibility(webView.Get(), g_webViewController.Get());
    const std::wstring htmlPath = AppAssetUrl(kSettingsHtml);
    webView->Navigate(htmlPath.c_str());
}

void RequestSettingsNavigation() {
    if (g_settingsNavigationStarted || !g_webViewController) {
        return;
    }
    ComPtr<ICoreWebView2> webView;
    if (SUCCEEDED(g_webViewController->get_CoreWebView2(&webView)) && webView) {
        StartSettingsNavigation(webView);
    }
}

void InitializeSettingsWebView(HWND hwnd) {
    // The controller is created at startup, but the document is loaded only
    // when Settings is actually opened. That keeps the first-open timing
    // meaningful and avoids running page scripts in an unused hidden window.
    CreateWebView(hwnd, &g_webViewController, [](ComPtr<ICoreWebView2>& webView) {
        if (g_settingsOpenRequested) {
            StartSettingsNavigation(webView);
        }
    });
}

}  // namespace pomodorolockcpp
