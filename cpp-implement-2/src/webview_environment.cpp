#include "app.h"

namespace wordlock {

void InitializeWebViewEnvironment() {
    if (g_webViewEnvironment.started) {
        return;
    }
    g_webViewEnvironment.started = true;

    // Force the discrete GPU in the real app. Test harnesses inject keystrokes
    // via HWND messages, which this Chromium flag makes unreliable.
    ComPtr<ICoreWebView2EnvironmentOptions> options;
    if (!IsTestModeEnabled()) {
        auto requested = Microsoft::WRL::Make<CoreWebView2EnvironmentOptions>();
        requested->put_AdditionalBrowserArguments(L"--force_high_performance_gpu");
        options = requested;
    }

    HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(
        nullptr, nullptr, options.Get(),
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            [](HRESULT result, ICoreWebView2Environment* environment) -> HRESULT {
                if (FAILED(result) || environment == nullptr) {
                    g_webViewEnvironment.failed = true;
                    g_webViewEnvironment.failure = FAILED(result) ? result : E_FAIL;
                    DrainPendingWebViewCreates();
                    return result;
                }
                g_webViewEnvironment.environment = environment;
                environment->QueryInterface(
                    IID_PPV_ARGS(&g_webViewEnvironment.environment2));

                std::wstring assetFolder = GetExecutableDirectory();
                if (!assetFolder.empty() && assetFolder.back() == L'\\') {
                    assetFolder.pop_back();
                }
                g_webViewEnvironment.assetFolder = assetFolder;

                ComPtr<ICoreWebView2_3> environment3;
                if (SUCCEEDED(environment->QueryInterface(IID_PPV_ARGS(&environment3))) &&
                    environment3) {
                    g_webViewEnvironment.hasVirtualHostMapping =
                        SUCCEEDED(environment3->SetVirtualHostNameToFolderMapping(
                            L"app", assetFolder.c_str(),
                            COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_ALLOW));
                }
                g_webViewEnvironment.ready = true;
                DrainPendingWebViewCreates();
                return S_OK;
            }).Get());

    if (FAILED(hr)) {
        g_webViewEnvironment.failed = true;
        g_webViewEnvironment.failure = hr;
        DrainPendingWebViewCreates();
    }
}

void DrainPendingWebViewCreates() {
    std::vector<PendingWebViewCreate> pending;
    pending.swap(g_pendingWebViewCreates);
    for (const PendingWebViewCreate& request : pending) {
        if (g_webViewEnvironment.failed) {
            ReportWebViewError(request.hwnd, L"{\"webviewEnvironmentFailed\":true}",
                               L"WebView2 environment initialization failed.");
        } else {
            CreateControllerForWindow(request.hwnd, request.controllerOut, request.onReady);
        }
    }
}

void RequestWebViewController(HWND hwnd, ComPtr<ICoreWebView2Controller>* controllerOut,
                              WebViewReady onReady) {
    if (!g_webViewEnvironment.started) {
        InitializeWebViewEnvironment();
    }
    if (g_webViewEnvironment.failed) {
        ReportWebViewError(hwnd, L"{\"webviewEnvironmentFailed\":true}",
                           L"WebView2 environment initialization failed.");
        return;
    }
    if (!g_webViewEnvironment.ready) {
        PendingWebViewCreate request;
        request.hwnd = hwnd;
        request.controllerOut = controllerOut;
        request.onReady = onReady;
        g_pendingWebViewCreates.push_back(std::move(request));
        return;
    }
    CreateControllerForWindow(hwnd, controllerOut, onReady);
}

}  // namespace wordlock
