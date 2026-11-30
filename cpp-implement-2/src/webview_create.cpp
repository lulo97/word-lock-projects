#include "app.h"

namespace pomodorolockcpp {

void CreateWebView(HWND hwnd, ComPtr<ICoreWebView2Controller>* controllerOut,
                   WebViewReady onReady) {
    RequestWebViewController(hwnd, controllerOut, onReady);
}

}  // namespace pomodorolockcpp
