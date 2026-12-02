#include "app.h"

namespace pomodorolockcpp {

void InitializeWebView(HWND hwnd, const wchar_t* htmlFile,
                       ComPtr<ICoreWebView2Controller>* controllerOut) {
    const std::wstring htmlPath = AppAssetUrl(htmlFile);
    const std::wstring htmlFileValue(htmlFile);
    CreateWebView(hwnd, controllerOut,
                  [htmlPath, htmlFileValue, controllerOut](ComPtr<ICoreWebView2>& webView) {
                      InstallTestDomDump(webView.Get(), htmlFileValue.c_str());
                      InstallInitialNavigationVisibility(webView.Get(), controllerOut->Get());
                      webView->Navigate(htmlPath.c_str());
                  });
}
void InitializeMainWebView(HWND hwnd, TaskType task) {
    const int generation = ++g_mainWebViewGeneration;
    auto controllerRequest = std::make_shared<ComPtr<ICoreWebView2Controller>>();
    g_mainWebViewControllerRequest = controllerRequest;
    CreateWebView(hwnd, controllerRequest.get(),
                   [generation, task, controllerRequest](ComPtr<ICoreWebView2>& webView) {
        ComPtr<ICoreWebView2Controller> controller = *controllerRequest;
        if (generation != g_mainWebViewGeneration || g_isQuitting) {
            if (controller) {
                UnregisterWebViewBinding(controller.Get());
                controller->Close();
                controllerRequest->Reset();
            }
            if (g_mainWebViewControllerRequest == controllerRequest) g_mainWebViewControllerRequest.reset();
            return;
        }
        if (!controller || !webView) {
            if (g_mainWebViewControllerRequest == controllerRequest) g_mainWebViewControllerRequest.reset();
            return;
        }
        g_mainViewController = controller;
        g_mainWebViewInitialized = true;
        if (g_mainWebViewControllerRequest == controllerRequest) g_mainWebViewControllerRequest.reset();
        InstallMainNavigationVisibility(webView.Get(), controller.Get());
        InstallTaskInputFocus(webView.Get(), controller.Get());
        InstallTestDomDump(webView.Get(), TaskAsset(task));
        NavigateMainToTask(task);
    });
}
}  // namespace pomodorolockcpp
