// Reusable sidebar chat for llama-server's OpenAI-compatible streaming API.
(function () {
  'use strict';

  var CFG = window.appConfig.chat;
  var el = {};
  var S = window.ChatInternal = {
    CFG: CFG,
    BASE: CFG.base,
    MAX_TURNS: CFG.maxTurns,
    MIN_CHAT_WIDTH: CFG.minWidth,
    MAX_CHAT_RATIO: CFG.maxWidthRatio,
    DEFAULT_CHAT_WIDTH: CFG.defaultWidth,
    el: el,
    history: [],
    controller: null,
    ready: false,
    getContext: null,
    storageKey: null,
    reply: '',
    replySaved: false,
    thinkTimer: null,
    modelName: null,
    refreshing: false,
    loadingModel: false,
    chatWidth: CFG.defaultWidth,
    dragStart: null,
    renderPending: false
  };

  S.store = function () {
    try { return window.sessionStorage;
    } catch (e) { return null;
    }
  };

  S.loadState = function () {
    var s = S.store();
    if (!s || !S.storageKey) return null;
    try {
      var raw = s.getItem(S.storageKey);
      return raw ? JSON.parse(raw) : null;
    } catch (e) { return null;
    }
  };

  S.saveState = function () {
    var s = S.store();
    if (!s || !S.storageKey) return;
    try {
      s.setItem(S.storageKey, JSON.stringify({
        history: S.history.slice(-S.MAX_TURNS * 2),
        open: !el.panel.hidden,
        width: S.chatWidth
      }));
    } catch (e) { /* storage unavailable or full */ }
  };

  S.withTimeout = function (ms) {
    var ctl = new AbortController();
    var t = setTimeout(function () { ctl.abort(); }, ms);
    return { signal: ctl.signal, done: function () { clearTimeout(t);
    } };
  };

  S.delay = function (ms) {
    return new Promise(function (resolve) { setTimeout(resolve, ms); });
  };
})();
