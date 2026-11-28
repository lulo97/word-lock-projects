#include "app.h"

namespace wordlock {

void CreateWebView(HWND hwnd, ComPtr<ICoreWebView2Controller>* controllerOut,
                   WebViewReady onReady) {
    RequestWebViewController(hwnd, controllerOut, onReady);
}

}  // namespace wordlock
