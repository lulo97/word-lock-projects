#include "app.h"

#include <memory>

namespace wordlock {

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
                controllerRef->put_IsVisible(FALSE);
                return S_OK;
            }).Get(),
        nullptr);

    webView->add_NavigationCompleted(
        Callback<ICoreWebView2NavigationCompletedEventHandler>(
            [controllerRef, latestNavigationId](
                ICoreWebView2*, ICoreWebView2NavigationCompletedEventArgs* args) -> HRESULT {
                UINT64 id = 0;
                const bool isLatest =
                    args && SUCCEEDED(args->get_NavigationId(&id)) &&
                    id == *latestNavigationId;
                if (isLatest) {
                    controllerRef->put_IsVisible(TRUE);
                }
                return S_OK;
            }).Get(),
        nullptr);
}

}  // namespace wordlock
