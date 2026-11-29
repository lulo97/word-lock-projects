#include "app.h"

namespace wordlock {

void InstallTestDomDump(ICoreWebView2* webView, const wchar_t* htmlFile) {
    if (!IsTestDomDumpEnabled()) return;
    const std::wstring domHtmlFile(htmlFile != nullptr ? htmlFile : L"");
    const bool settingsDump = wcscmp(htmlFile, kSettingsHtml) == 0;
    const bool ignoreDump = wcscmp(htmlFile, kIgnoreWordsHtml) == 0;
    const bool dumbbellDump = wcscmp(htmlFile, kDumbbellHtml) == 0;
    const bool squatDump = wcscmp(htmlFile, kSquatHtml) == 0;
    const bool alphabetDump = wcscmp(htmlFile, kAlphabetHtml) == 0;
    const bool wordDump = wcscmp(htmlFile, kEnglishHtml) == 0 ||
                          wcscmp(htmlFile, kJapaneseHtml) == 0;
    if (!settingsDump && !ignoreDump && !dumbbellDump && !squatDump &&
        !alphabetDump && !wordDump) return;
    const std::wstring dumpScript = alphabetDump
        ? L"JSON.stringify({romaji:(document.getElementById('romaji')||{}).textContent,"
          L"example:(document.getElementById('example')||{}).textContent,"
          L"feedback:(document.getElementById('feedback')||{}).textContent,"
          L"score:(document.getElementById('score')||{}).textContent})"
        : dumbbellDump
        ? L"JSON.stringify({status:(document.getElementById('status')||{}).innerText,"
          L"overall:(document.getElementById('overall')||{}).innerText,"
          L"mock:window.__dumbbellMock||null})"
        : squatDump
        ? L"JSON.stringify({status:(document.getElementById('status')||{}).innerText,"
          L"reps:(document.getElementById('squat-reps')||{}).innerText,"
          L"stage:(document.getElementById('squat-stage')||{}).innerText,"
          L"movement:(document.getElementById('squat-movement')||{}).innerText,"
          L"pose:(document.getElementById('pose-info')||{}).innerText})"
        : wordDump
              ? L"JSON.stringify({word:(document.getElementById('word')||{}).textContent,"
                L"id:(document.getElementById('word')||{}).dataset.id,"
                L"answer:(document.getElementById('answer')||{}).value,"
                L"feedback:(document.getElementById('feedback')||{}).textContent})"
              : L"document.body ? document.body.innerText : ''";
    webView->add_NavigationCompleted(
        Callback<ICoreWebView2NavigationCompletedEventHandler>(
            [dumpScript, domHtmlFile](ICoreWebView2* sender,
                         ICoreWebView2NavigationCompletedEventArgs* args) -> HRESULT {
                BOOL success = FALSE;
                const bool failed = args == nullptr || FAILED(args->get_IsSuccess(&success));
                if (failed || !success) {
                    WriteTestDomDump(failed ? L"{\"navigationResultFailed\":true}"
                                            : L"{\"navigationFailed\":true}");
                    return S_OK;
                }
                ComPtr<ICoreWebView2> view = sender;
                const HRESULT hr = view->ExecuteScript(
                    dumpScript.c_str(),
                    Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
                        [view, domHtmlFile](HRESULT result, LPCWSTR resultJson) -> HRESULT {
                            if (FAILED(result) || resultJson == nullptr) {
                                WriteTestDomDump(L"{\"domScriptFailed\":true}");
                            } else {
                                WriteTestDomDump(resultJson);
                                ExecuteTestCommand(view.Get(), domHtmlFile.c_str());
                            }
                            return S_OK;
                        }).Get());
                if (FAILED(hr)) WriteTestDomDump(L"{\"domScriptStartFailed\":true}");
                return S_OK;
            }).Get(),
        nullptr);
}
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
}  // namespace wordlock
