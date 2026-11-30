#include "app.h"

namespace pomodorolockcpp {

void CancelPendingWebViewCreatesFor(ComPtr<ICoreWebView2Controller>* controllerOut) {
    g_pendingWebViewCreates.erase(
        std::remove_if(g_pendingWebViewCreates.begin(), g_pendingWebViewCreates.end(),
                       [controllerOut](const PendingWebViewCreate& request) {
                           return request.controllerOut == controllerOut;
                       }),
        g_pendingWebViewCreates.end());
}

void DestroyMainWebView() {
    // 1. Invalidate all older asynchronous creation callbacks.
    ++g_mainWebViewGeneration;

    // 2. Cancel a controller request that is still waiting
    //    for the WebView2 environment.
    if (g_mainWebViewControllerRequest) {
        CancelPendingWebViewCreatesFor(
            g_mainWebViewControllerRequest.get());

        g_mainWebViewControllerRequest.reset();
    }

    // 3. Hide and destroy the current main WebView controller.
    if (g_mainViewController) {
        g_mainViewController->put_IsVisible(FALSE);

        UnregisterWebViewBinding(
            g_mainViewController.Get());

        g_mainViewController->Close();

        g_mainViewController.Reset();
    }

    // 4. Mark the main WebView as uninitialized.
    g_mainWebViewInitialized = false;

    // 5. Allow the next WebView to write a new test DOM dump.
    ResetTestDomDump();
}

void SuspendMainWebViewForTaskChange() {
    if (kKillMainWebViewOnTaskFinish) {
        DestroyMainWebView();
        return;
    }
    if (g_mainViewController) {
        g_mainViewController->put_IsVisible(FALSE);
    }
}

}  // namespace pomodorolockcpp
