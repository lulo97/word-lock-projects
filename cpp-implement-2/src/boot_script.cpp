#include "app.h"

namespace pomodorolockcpp {

std::wstring BuildBootScript(const std::wstring& theme) {
    std::wstring script = LR"JS((function () {
  'use strict';
  window.appConfig = __APP_CONFIG__;
  var pending = {}, listeners = {}, seq = 0, exiting = false;
  function send(message) { if (window.chrome && window.chrome.webview) window.chrome.webview.postMessage(message); }
  function emit(type, data) { (listeners[type] || []).forEach(function (callback) { try { callback(data); } catch (error) {} }); }
  function applyTheme(value) {
    try {
      if (!document.documentElement) {
        var observer = new MutationObserver(function () {
          if (document.documentElement) { observer.disconnect(); document.documentElement.dataset.theme = value; }
        });
        observer.observe(document, { childList: true });
        return;
      }
      document.documentElement.dataset.theme = value;
    } catch (error) {}
  }
  var api = {
    theme: "__THEME__",
    call: function (type, params) { return new Promise(function (resolve, reject) {
      var id = 'm' + (++seq);
      pending[id] = { resolve: resolve, reject: reject };
      var message = { type: type, id: id };
      if (params) Object.keys(params).forEach(function (key) { message[key] = params[key]; });
      send(message);
    }); },
    send: function (type, params) {
      var message = { type: type };
      if (params) Object.keys(params).forEach(function (key) { message[key] = params[key]; });
      send(message);
    },
    on: function (type, callback) { if (!listeners[type]) listeners[type] = []; listeners[type].push(callback); },
    reveal: function (afterShown) {
      var root = document.documentElement;
      requestAnimationFrame(function () { requestAnimationFrame(function () {
        if (!exiting) root.removeAttribute('data-loading');
        if (afterShown) { try { afterShown(); } catch (error) {} }
      }); });
    },
    exitTask: function () {
      if (exiting) return;
      exiting = true;
      var sent = false;
      function go() { if (sent) return; sent = true; send({ type: 'app:exitInfo' }); }
      document.documentElement.setAttribute('data-loading', '');
      requestAnimationFrame(function () { requestAnimationFrame(go); });
      setTimeout(go, __EXIT_FALLBACK_MS__);
    }
  };
  var closeHandled = false;
  api.onCloseRequest = function (fn) { closeHandled = true; api.on('app:requestClose', fn); };
  api.on('app:requestClose', function () { if (!closeHandled) send({ type: 'app:skipInfo' }); });
  window.app = api;
  window.__POMODOROLOCKCPP_DUMBBELL_MOCK__ = __DUMBBELL_MOCK__;
  window.__POMODOROLOCKCPP_SQUAT_MOCK__ = __SQUAT_MOCK__;
  window.__POMODOROLOCKCPP_ALPHABET_AUTO_DONE__ = __ALPHABET_AUTO_DONE__;
  window.__POMODOROLOCKCPP_DUMBBELL_VIDEO__ = __DUMBBELL_VIDEO__;
  window.__POMODOROLOCKCPP_CPU_LERP_EMA_REFERENCE__ = __CPU_LERP_EMA_REFERENCE__;
  applyTheme(api.theme);
  api.on('theme:changed', function (data) { try { if (document.documentElement && data && data.theme) document.documentElement.dataset.theme = data.theme; } catch (error) {} });
  if (window.chrome && window.chrome.webview) {
    window.chrome.webview.addEventListener('message', function (event) {
      var data = event.data;
      if (!data || !data.type) return;
      if (data.type === 'response') {
        var request = pending[data.id];
        if (!request) return;
        delete pending[data.id];
        if (data.ok) request.resolve(data.result); else request.reject(new Error(data.error || 'Host request failed'));
        return;
      }
      emit(data.type, data);
    });
  }
  document.addEventListener('DOMContentLoaded', function () {
    setTimeout(function () { if (!exiting && document.documentElement) document.documentElement.removeAttribute('data-loading'); }, __LOADING_SAFETY_MS__);
  });
  api.call('theme:get').then(function (value) { if (value) applyTheme(value); }).catch(function () {});
})();)JS";
    const std::pair<std::wstring, std::wstring> replacements[] = {
        {L"__APP_CONFIG__", BuildWebViewConfigJson()},
        {L"__THEME__", JsonEscape(theme)},
        {L"__DUMBBELL_MOCK__", BoolLiteral(EnvFlagEnabled(kDumbbellMockEnv))},
        {L"__SQUAT_MOCK__", BoolLiteral(EnvFlagEnabled(kSquatMockEnv))},
        {L"__ALPHABET_AUTO_DONE__", BoolLiteral(EnvFlagEnabled(kAlphabetAutoDoneEnv))},
        {L"__DUMBBELL_VIDEO__", JsLiteral(GetEnvironmentValue(kDumbbellVideoEnv))},
        {L"__CPU_LERP_EMA_REFERENCE__", BoolLiteral(!GetEnvironmentValue(kCpuLerpEmaReferenceOutEnv).empty())},
        {L"__EXIT_FALLBACK_MS__", std::to_wstring(kExitFallbackMs)},
        {L"__LOADING_SAFETY_MS__", std::to_wstring(kLoadingSafetyMs)},
    };
    for (const auto& [placeholder, value] : replacements) {
        const size_t pos = script.find(placeholder);
        if (pos != std::wstring::npos) script.replace(pos, placeholder.size(), value);
    }
    return script;
}

}  // namespace pomodorolockcpp
