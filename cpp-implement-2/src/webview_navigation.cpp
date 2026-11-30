#include "app.h"

#include <memory>

namespace pomodorolockcpp {

void InstallMainNavigationVisibility(ICoreWebView2* webView,
                                     ICoreWebView2Controller* controller) {
    if (!webView || !controller) {
        return;
    }

    ComPtr<ICoreWebView2Controller> controllerRef(controller);
    auto latestNavigationId = std::make_shared<UINT64>(0);

    webView->add_NavigationStarting(
        Callback<ICoreWebView2NavigationStartingEventHandler>(
            [controllerRef, latestNavigationId](
                ICoreWebView2*, ICoreWebView2NavigationStartingEventArgs* args) -> HRESULT {
                UINT64 id = 0;
                if (args && SUCCEEDED(args->get_NavigationId(&id))) {
                    *latestNavigationId = id;
                }

                // Input -> info/result keeps the old page on screen until the new one
                // commits. Starting a task is hidden explicitly by NavigateMainToTask.
                bool keepVisible = false;
                LPWSTR uri = nullptr;
                if (args && SUCCEEDED(args->get_Uri(&uri)) && uri) {
                    const std::wstring target(uri);
                    CoTaskMemFree(uri);
                    keepVisible = target.find(kInfoPageSuffix) != std::wstring::npos ||
                                  target.find(kResultPageSuffix) != std::wstring::npos;
                }
                if (!keepVisible) {
                    controllerRef->put_IsVisible(FALSE);
                }
                return S_OK;
            }).Get(),
        nullptr);

    webView->add_NavigationCompleted(
        Callback<ICoreWebView2NavigationCompletedEventHandler>(
            [controllerRef, latestNavigationId](
                ICoreWebView2* sender, ICoreWebView2NavigationCompletedEventArgs* args) -> HRESULT {
                BOOL success = FALSE;
                if (args == nullptr || FAILED(args->get_IsSuccess(&success)) || !success) {
                    // A failed or stale navigation must never reveal the old
                    // document while the next task is being prepared.
                    return S_OK;
                }

                UINT64 id = 0;
                const bool isLatest =
                    SUCCEEDED(args->get_NavigationId(&id)) && id == *latestNavigationId;
                if (isLatest) {
                    LPWSTR source = nullptr;
                    if (sender && SUCCEEDED(sender->get_Source(&source)) && source) {
                        const std::wstring uri(source);
                        CoTaskMemFree(source);
                        const std::size_t slash = uri.find_last_of(L'/');
                        const std::wstring page =
                            slash == std::wstring::npos ? uri : uri.substr(slash + 1);
                        AppendTestMessageLog(L"test:main-controller-visible:" + page);
                    }
                    controllerRef->put_IsVisible(TRUE);
                }
                return S_OK;
            }).Get(),
        nullptr);
}

void InstallInitialNavigationVisibility(ICoreWebView2* webView,
                                        ICoreWebView2Controller* controller) {
    if (!webView || !controller) {
        return;
    }
    ComPtr<ICoreWebView2Controller> controllerRef(controller);
    webView->add_NavigationCompleted(
        Callback<ICoreWebView2NavigationCompletedEventHandler>(
            [controllerRef](ICoreWebView2*,
                            ICoreWebView2NavigationCompletedEventArgs* args) -> HRESULT {
                BOOL success = FALSE;
                if (args && SUCCEEDED(args->get_IsSuccess(&success)) && success) {
                    controllerRef->put_IsVisible(TRUE);
                }
                return S_OK;
            }).Get(),
        nullptr);
}

}  // namespace pomodorolockcpp
