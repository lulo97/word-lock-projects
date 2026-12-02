(function () {
  'use strict';
  var S = window.ChatInternal;
  var CFG = S.CFG, el = S.el;

  function setOpen(open) {
    el.panel.hidden = !open;
    document.body.classList.toggle('chat-open', open);
    if (open) S.refresh();
    S.saveState();
  }

  window.Chat = {
    init: function (opts) {
      S.getContext = opts.getContext;
      S.storageKey = opts.key || null;
      var state = S.loadState();
      if (state && Array.isArray(state.history)) {
        S.history = state.history.slice(-S.MAX_TURNS * 2);
      }
      ['panel', 'toggle', 'close', 'status', 'statusText', 'spinner', 'log',
       'text', 'send', 'retry', 'modelRow', 'modelName', 'modelSpinner', 'reload',
       'resize']
        .forEach(function (k) {
          el[k] = document.getElementById('chat' + k[0].toUpperCase() + k.slice(1));
        });
      S.applyChatWidth(state && typeof state.width === 'number' ? state.width : S.DEFAULT_CHAT_WIDTH);
      S.history.forEach(function (m) {
        if (m.role === 'user' || m.role === 'assistant') S.addMsg(m.role, m.content);
      });
      el.toggle.onclick = function () { setOpen(true);
      };
      el.close.onclick = function () { setOpen(false);
      };
      el.retry.onclick = function () { S.refresh(true);
      };
      el.reload.onclick = function () { S.loadModel(true);
      };
      el.log.addEventListener('click', function (e) {
        var a = e.target.closest && e.target.closest('a');
        if (!a) return;
        e.preventDefault();
        if (window.app && window.app.send) window.app.send('shell:open', { url: a.href });
      });
      el.resize.addEventListener('pointerdown', S.resizeDown);
      el.resize.addEventListener('pointermove', S.resizeMove);
      el.resize.addEventListener('pointerup', S.resizeUp);
      el.resize.addEventListener('pointercancel', S.resizeUp);
      el.resize.addEventListener('dblclick', function () { S.applyChatWidth(S.DEFAULT_CHAT_WIDTH); S.saveState(); });
      window.addEventListener('resize', function () { S.applyChatWidth(S.chatWidth); });
      el.send.onclick = function () { S.controller ? S.controller.abort() : S.send();
      };
      el.text.addEventListener('keydown', function (e) {
        if (e.key === 'Enter' && !e.shiftKey) { e.preventDefault();
        S.send();
        }
      });
      el.text.disabled = el.send.disabled = true;
      if (state && state.open) setOpen(true);
      window.addEventListener('beforeunload', function () {
        S.stopThinking();
        if (S.controller) { S.controller.abort();
        S.saveReply();
        }
        S.saveState();
      });
    }
  };
})();
