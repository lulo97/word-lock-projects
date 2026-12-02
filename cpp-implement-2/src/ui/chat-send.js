(function () {
  'use strict';
  var S = window.ChatInternal;
  var CFG = S.CFG, el = S.el;

  S.send = async function () {
    var text = el.text.value.trim();
    if (!text || !S.ready || S.controller) return;
    el.text.value = '';
    S.addMsg('user', text);
    S.history.push({ role: 'user', content: text });
    var bubble = S.addMsg('assistant', '');
    S.reply = '';
    S.replySaved = false;
    S.controller = new AbortController();
    el.send.textContent = 'Stop';
    S.startThinking(bubble);
    S.saveState();
    try {
      var payload = {
        stream: true,
        messages: [{ role: 'system', content: S.getContext() }]
          .concat(S.history.slice(-S.MAX_TURNS * 2))
      };
      if (S.modelName) payload.model = S.modelName;
      var res = await fetch(S.BASE + CFG.completionsPath, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        signal: S.controller.signal,
        body: JSON.stringify(payload)
      });
      if (!res.ok) throw new Error('Server returned ' + res.status);
      var reader = res.body.getReader(), dec = new TextDecoder(), buf = '';
      for (;;) {
        var r = await reader.read();
        if (r.done) break;
        buf += dec.decode(r.value, { stream: true });
        var lines = buf.split('\n');
        buf = lines.pop();
        for (var i = 0; i < lines.length; i++) {
          var line = lines[i].trim();
          if (line.indexOf('data:') !== 0) continue;
          var data = line.slice(5).trim();
          if (data === '[DONE]') continue;
          try {
            var delta = JSON.parse(data).choices[0].delta.content;
            if (delta) {
              S.stopThinking();
              S.reply += delta;
              S.scheduleRender(bubble);
            }
          } catch (e) { /* partial JSON, ignore */ }
        }
      }
      S.saveReply();
    } catch (e) {
      S.stopThinking();
      if (e.name !== 'AbortError') {
        bubble.dataset.role = 'error';
        bubble.textContent = 'Chat failed: ' + e.message;
        S.refresh();
      } else {
        S.saveReply();
      }
    } finally {
      S.stopThinking();
      if (bubble.dataset.role === 'assistant') {
        if (S.reply) S.renderMd(bubble, S.reply);
        else bubble.textContent = '';
      }
      S.controller = null;
      el.send.textContent = 'Send';
      S.saveState();
    }
  };
})();
