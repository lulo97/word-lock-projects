(function () {
  'use strict';
  var api = window.app;
  var closeHandled = false;
  api.onCloseRequest = function (fn) {
    closeHandled = true;
    api.on('app:requestClose', fn);
  };
  api.on('app:requestClose', function () {
    if (!closeHandled) api._send({ type: 'app:skipInfo' });
  });
  window.__POMODOROLOCKCPP_DUMBBELL_MOCK__ = __DUMBBELL_MOCK__;
  window.__POMODOROLOCKCPP_SQUAT_MOCK__ = __SQUAT_MOCK__;
  window.__POMODOROLOCKCPP_ALPHABET_AUTO_DONE__ = __ALPHABET_AUTO_DONE__;
  window.__POMODOROLOCKCPP_DUMBBELL_VIDEO__ = __DUMBBELL_VIDEO__;
  window.__POMODOROLOCKCPP_CPU_LERP_EMA_REFERENCE__ = __CPU_LERP_EMA_REFERENCE__;
  api._applyTheme(api.theme);
  api.on('theme:changed', function (data) {
    try {
      if (document.documentElement && data && data.theme) {
        document.documentElement.dataset.theme = data.theme;
      }
    } catch (error) {}
  });
  if (window.chrome && window.chrome.webview) {
    window.chrome.webview.addEventListener('message', function (event) {
      var data = event.data;
      if (!data || !data.type) return;
      if (data.type === 'response') {
        var request = api._pending[data.id];
        if (!request) return;
        delete api._pending[data.id];
        if (data.ok) request.resolve(data.result);
        else request.reject(new Error(data.error || 'Host request failed'));
        return;
      }
      api._emit(data.type, data);
    });
  }
  document.addEventListener('DOMContentLoaded', function () {
    setTimeout(function () {
      if (!api.exiting && document.documentElement) {
        document.documentElement.removeAttribute('data-loading');
      }
    }, __LOADING_SAFETY_MS__);
  });
  api.call('theme:get').then(function (value) {
    if (value) api._applyTheme(value);
  }).catch(function () {});
})();
