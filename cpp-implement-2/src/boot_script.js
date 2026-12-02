(function () {
  'use strict';
  window.appConfig = __APP_CONFIG__;
  var pending = {}, listeners = {}, seq = 0;
  function send(message) {
    if (window.chrome && window.chrome.webview) window.chrome.webview.postMessage(message);
  }
  function emit(type, data) {
    (listeners[type] || []).forEach(function (callback) {
      try { callback(data); } catch (error) {}
    });
  }
  function applyTheme(value) {
    try {
      if (!document.documentElement) {
        var observer = new MutationObserver(function () {
          if (document.documentElement) {
            observer.disconnect();
            document.documentElement.dataset.theme = value;
          }
        });
        observer.observe(document, { childList: true });
        return;
      }
      document.documentElement.dataset.theme = value;
    } catch (error) {}
  }
  var api = {
    theme: "__THEME__",
    exiting: false,
    call: function (type, params) {
      return new Promise(function (resolve, reject) {
        var id = 'm' + (++seq);
        pending[id] = { resolve: resolve, reject: reject };
        var message = { type: type, id: id };
        if (params) Object.keys(params).forEach(function (key) { message[key] = params[key]; });
        send(message);
      });
    },
    send: function (type, params) {
      var message = { type: type };
      if (params) Object.keys(params).forEach(function (key) { message[key] = params[key]; });
      send(message);
    },
    on: function (type, callback) {
      if (!listeners[type]) listeners[type] = [];
      listeners[type].push(callback);
    },
    reveal: function (afterShown) {
      var root = document.documentElement;
      requestAnimationFrame(function () {
        requestAnimationFrame(function () {
          if (!api.exiting) root.removeAttribute('data-loading');
          if (afterShown) { try { afterShown(); } catch (error) {} }
        });
      });
    },
    exitTask: function () {
      if (api.exiting) return;
      api.exiting = true;
      var sent = false;
      function go() {
        if (sent) return;
        sent = true;
        send({ type: 'app:exitInfo' });
      }
      document.documentElement.setAttribute('data-loading', '');
      requestAnimationFrame(function () { requestAnimationFrame(go); });
      setTimeout(go, __EXIT_FALLBACK_MS__);
    }
  };
  api._send = send;
  api._emit = emit;
  api._applyTheme = applyTheme;
  api._pending = pending;
  window.app = api;
})();
