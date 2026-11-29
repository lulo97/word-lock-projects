#include "app.h"

namespace wordlock {

std::wstring BuildBootScript(const std::wstring& theme) {
    std::wstring script = LR"JS((function () {
  'use strict';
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
  window.app = api;
  window.__WORDLOCK_DUMBBELL_MOCK__ = __DUMBBELL_MOCK__;
  window.__WORDLOCK_SQUAT_MOCK__ = __SQUAT_MOCK__;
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
    const size_t themePosition = script.find(L"__THEME__");
    if (themePosition != std::wstring::npos) script.replace(themePosition, 9, JsonEscape(theme));
    const std::wstring mockPlaceholder = L"__DUMBBELL_MOCK__";
    const size_t mockPosition = script.find(mockPlaceholder);
    if (mockPosition != std::wstring::npos) {
        script.replace(mockPosition, mockPlaceholder.size(),
                       BoolLiteral(EnvFlagEnabled(kDumbbellMockEnv)));
    }
    const std::wstring squatMockPlaceholder = L"__SQUAT_MOCK__";
    const size_t squatMockPosition = script.find(squatMockPlaceholder);
    if (squatMockPosition != std::wstring::npos) {
        script.replace(squatMockPosition, squatMockPlaceholder.size(),
                       BoolLiteral(EnvFlagEnabled(kSquatMockEnv)));
    }
    const std::wstring exitPlaceholder = L"__EXIT_FALLBACK_MS__";
    const size_t exitPosition = script.find(exitPlaceholder);
    if (exitPosition != std::wstring::npos) script.replace(exitPosition, exitPlaceholder.size(), std::to_wstring(kExitFallbackMs));
    const std::wstring loadingPlaceholder = L"__LOADING_SAFETY_MS__";
    const size_t loadingPosition = script.find(loadingPlaceholder);
    if (loadingPosition != std::wstring::npos) script.replace(loadingPosition, loadingPlaceholder.size(), std::to_wstring(kLoadingSafetyMs));
    return script;
}

}  // namespace wordlock
