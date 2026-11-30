#include "app.h"

namespace pomodorolockcpp {

void ConfigureWebViewPermissions(ICoreWebView2* webView) {
    ComPtr<ICoreWebView2_4> webView4;
    if (SUCCEEDED(webView->QueryInterface(IID_PPV_ARGS(&webView4))) && webView4) {
        webView4->add_PermissionRequested(
            Callback<ICoreWebView2PermissionRequestedEventHandler>(
                [](ICoreWebView2*, ICoreWebView2PermissionRequestedEventArgs* args) -> HRESULT {
                    COREWEBVIEW2_PERMISSION_KIND kind{};
                    args->get_PermissionKind(&kind);
                    args->put_State(kind == COREWEBVIEW2_PERMISSION_KIND_CAMERA
                                        ? COREWEBVIEW2_PERMISSION_STATE_ALLOW
                                        : COREWEBVIEW2_PERMISSION_STATE_DENY);
                    return S_OK;
                }).Get(),
            nullptr);
    }
}

void ConfigureControllerDefaults(ICoreWebView2Controller* controller) {
    ComPtr<ICoreWebView2Controller2> controller2;
    if (SUCCEEDED(controller->QueryInterface(IID_PPV_ARGS(&controller2))) && controller2) {
        const ThemePalette palette = GetThemePalette(g_settings.theme);
        COREWEBVIEW2_COLOR background{};
        background.A = kOpaqueAlpha;
        background.R = GetRValue(palette.background);
        background.G = GetGValue(palette.background);
        background.B = GetBValue(palette.background);
        controller2->put_DefaultBackgroundColor(background);
    }
}

void ConfigureWebViewResources(ICoreWebView2* webView,
                               ComPtr<ICoreWebView2Environment> environmentRef,
                               ComPtr<ICoreWebView2Environment2> environment2,
                               std::wstring assetFolder, bool hasVirtualHostMapping) {
    webView->AddWebResourceRequestedFilter(kAppResourceFilter,
                                           COREWEBVIEW2_WEB_RESOURCE_CONTEXT_ALL);
    webView->add_WebResourceRequested(
        Callback<ICoreWebView2WebResourceRequestedEventHandler>(
            [environmentRef, environment2, assetFolder, hasVirtualHostMapping](
                ICoreWebView2*, ICoreWebView2WebResourceRequestedEventArgs* args) -> HRESULT {
                return HandleAppWebResourceRequest(environment2, environmentRef, assetFolder,
                                                   hasVirtualHostMapping, args);
            }).Get(),
        nullptr);
}

}  // namespace pomodorolockcpp
