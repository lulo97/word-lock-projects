(function () {
  'use strict';
  var S = window.ChatInternal;
  var CFG = S.CFG, el = S.el;

  S.renderMd = function (node, text) {
    if (!window.marked || !window.DOMPurify) { node.textContent = text;
    return;
    }
    node.innerHTML = DOMPurify.sanitize(marked.parse(text, { gfm: true, breaks: true }));
    node.querySelectorAll('pre').forEach(function (pre) {
      var btn = document.createElement('button');
      btn.type = 'button';
      btn.className = 'chat-code-copy';
      btn.textContent = 'Copy';
      btn.onclick = function () {
        var code = pre.querySelector('code');
        var t = (code || pre).textContent;
        (navigator.clipboard ? navigator.clipboard.writeText(t) : Promise.reject())
          .catch(function () {
            var ta = document.createElement('textarea');
            ta.value = t;
            document.body.appendChild(ta);
            ta.select();
            try { document.execCommand('copy');
            } catch (e) {}
            ta.remove();
          })
          .finally(function () {
            btn.textContent = 'Copied';
            setTimeout(function () { btn.textContent = 'Copy'; }, CFG.copyResetMs);
          });
      };
      pre.appendChild(btn);
    });
  };

  // Throttle re-rendering to once per animation frame while streaming.
  S.scheduleRender = function (bubble) {
    if (S.renderPending) return;
    S.renderPending = true;
    var snapshot = S.reply;
    requestAnimationFrame(function () {
      S.renderPending = false;
      S.renderMd(bubble, snapshot);
      el.log.scrollTop = el.log.scrollHeight;
    });
  };

  S.addMsg = function (role, text) {
    var d = document.createElement('div');
    d.className = 'chat-msg';
    d.dataset.role = role;
    if (role === 'assistant' && text) S.renderMd(d, text);
    else d.textContent = text;
    el.log.appendChild(d);
    el.log.scrollTop = el.log.scrollHeight;
    return d;
  };

  S.startThinking = function (bubble) {
    var dots = 1;
    bubble.textContent = 'Think.';
    S.thinkTimer = setInterval(function () {
      dots = dots % 3 + 1;
      bubble.textContent = 'Think' + new Array(dots + 1).join('.');
    }, CFG.thinkingMs);
  };

  S.stopThinking = function () {
    if (S.thinkTimer) {
      clearInterval(S.thinkTimer);
      S.thinkTimer = null;
    }
  };

  S.saveReply = function () {
    if (S.replySaved) return;
    S.replySaved = true;
    if (S.reply) S.history.push({ role: 'assistant', content: S.reply });
  };
})();
