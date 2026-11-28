#include "app.h"

namespace wordlock {

void ReportWebViewError(HWND hwnd, const wchar_t* testDump, const wchar_t* message) {
    if (IsTestModeEnabled()) {
        WriteTestDomDump(testDump);
        return;
    }
    MessageBoxW(hwnd, message, L"Error", MB_ICONERROR | MB_OK);
}

void CreateControllerForWindow(HWND hwnd, ComPtr<ICoreWebView2Controller>* controllerOut,
                               WebViewReady onReady) {
    if (!g_webViewEnvironment.environment) {
        ReportWebViewError(hwnd, L"{\"webviewEnvironmentFailed\":true}",
                           L"WebView2 environment initialization failed.");
        return;
    }

    HRESULT hr = g_webViewEnvironment.environment->CreateCoreWebView2Controller(
        hwnd,
        Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
            [hwnd, controllerOut, onReady](HRESULT controllerResult,
                                           ICoreWebView2Controller* controllerRaw) -> HRESULT {
                if (FAILED(controllerResult) || controllerRaw == nullptr) {
                    ReportWebViewError(hwnd, L"{\"webviewControllerFailed\":true}",
                                       L"WebView2 controller initialization failed.");
                    return controllerResult;
                }
                *controllerOut = controllerRaw;
                ConfigureControllerDefaults(controllerRaw);
                // The native window may already be visible. Do not expose an
                // uninitialized WebView; navigation handlers reveal it when the
                // first document has actually loaded.
                controllerRaw->put_IsVisible(FALSE);
                UpdateWebViewBounds(hwnd, *controllerOut);

                ComPtr<ICoreWebView2> webView;
                if (SUCCEEDED((*controllerOut)->get_CoreWebView2(&webView)) && webView) {
                    ConfigureWebViewPermissions(webView.Get());
                    ConfigureWebViewResources(webView.Get(),
                                              g_webViewEnvironment.environment,
                                              g_webViewEnvironment.environment2,
                                              g_webViewEnvironment.assetFolder,
                                              g_webViewEnvironment.hasVirtualHostMapping);
                    InstallWebViewBridge(webView.Get(), controllerOut->Get(), onReady);
                }
                return S_OK;
            }).Get());

    if (FAILED(hr)) {
        ReportWebViewError(hwnd, L"{\"webviewControllerFailed\":true}",
                           L"WebView2 controller initialization failed.");
    }
}

}  // namespace wordlock
