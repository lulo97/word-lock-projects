// Reusable sidebar chat for llama-server's OpenAI-compatible streaming API.
(function () {
  'use strict';

  var CFG = window.appConfig.chat;
  var BASE = CFG.base;
  var MAX_TURNS = CFG.maxTurns;
  var MIN_CHAT_WIDTH = CFG.minWidth, MAX_CHAT_RATIO = CFG.maxWidthRatio, DEFAULT_CHAT_WIDTH = CFG.defaultWidth;
  var el = {}, history = [], controller = null, ready = false, getContext = null;
  var storageKey = null, reply = '', replySaved = false, thinkTimer = null;
  var modelName = null, refreshing = false, loadingModel = false;
  var chatWidth = DEFAULT_CHAT_WIDTH, dragStart = null;
  var renderPending = false;

  function store() {
    try { return window.sessionStorage; } catch (e) { return null; }
  }

  function loadState() {
    var s = store();
    if (!s || !storageKey) return null;
    try {
      var raw = s.getItem(storageKey);
      return raw ? JSON.parse(raw) : null;
    } catch (e) { return null; }
  }

  function saveState() {
    var s = store();
    if (!s || !storageKey) return;
    try {
      s.setItem(storageKey, JSON.stringify({
        history: history.slice(-MAX_TURNS * 2),
        open: !el.panel.hidden,
        width: chatWidth
      }));
    } catch (e) { /* storage unavailable or full */ }
  }

  function withTimeout(ms) {
    var ctl = new AbortController();
    var t = setTimeout(function () { ctl.abort(); }, ms);
    return { signal: ctl.signal, done: function () { clearTimeout(t); } };
  }

  function delay(ms) {
    return new Promise(function (resolve) { setTimeout(resolve, ms); });
  }

  function renderMd(node, text) {
    if (!window.marked || !window.DOMPurify) { node.textContent = text; return; }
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
            ta.value = t; document.body.appendChild(ta); ta.select();
            try { document.execCommand('copy'); } catch (e) {}
            ta.remove();
          })
          .finally(function () {
            btn.textContent = 'Copied';
            setTimeout(function () { btn.textContent = 'Copy'; }, CFG.copyResetMs);
          });
      };
      pre.appendChild(btn);
    });
  }

  // Throttle re-rendering to once per animation frame while streaming.
  function scheduleRender(bubble) {
    if (renderPending) return;
    renderPending = true;
    var snapshot = reply;
    requestAnimationFrame(function () {
      renderPending = false;
      renderMd(bubble, snapshot);
      el.log.scrollTop = el.log.scrollHeight;
    });
  }

  function maxChatWidth() {
    return Math.max(MIN_CHAT_WIDTH, Math.floor(window.innerWidth * MAX_CHAT_RATIO));
  }

  function applyChatWidth(px) {
    chatWidth = Math.min(Math.max(px, MIN_CHAT_WIDTH), maxChatWidth());
    document.body.style.setProperty('--chat-width', chatWidth + 'px');
  }

  function resizeDown(e) {
    if (e.button !== undefined && e.button !== 0) return;
    e.preventDefault();
    dragStart = { x: e.clientX, width: el.panel.getBoundingClientRect().width };
    el.resize.classList.add('is-dragging');
    document.body.classList.add('chat-resizing');
    try { el.resize.setPointerCapture(e.pointerId); } catch (err) { /* no capture */ }
  }

  function resizeMove(e) {
    if (!dragStart) return;
    applyChatWidth(dragStart.width + (dragStart.x - e.clientX));
  }

  function resizeUp(e) {
    if (!dragStart) return;
    dragStart = null;
    el.resize.classList.remove('is-dragging');
    document.body.classList.remove('chat-resizing');
    try { el.resize.releasePointerCapture(e.pointerId); } catch (err) { /* no capture */ }
    saveState();
  }

  async function checkHealth() {
    var req = withTimeout(CFG.timeoutMs);
    try {
      var res = await fetch(BASE + CFG.healthPath, { signal: req.signal });
      var json = await res.json();
      return res.ok && json.status === CFG.statusOk;
    } catch (e) {
      return false;
    } finally {
      req.done();
    }
  }

  async function fetchModelName() {
    var req = withTimeout(CFG.timeoutMs);
    try {
      var res = await fetch(BASE + CFG.modelsPath, { signal: req.signal });
      if (!res.ok) return null;
      var json = await res.json();
      var list = json && (Array.isArray(json.data) ? json.data :
                          (Array.isArray(json.models) ? json.models : []));
      var first = list[0];
      return first ? (first.id || first.name || first.model || null) : null;
    } catch (e) {
      return null;
    } finally {
      req.done();
    }
  }

  function hideModel() {
    modelName = null;
    el.modelName.textContent = '';
    el.modelRow.hidden = true;
  }

  async function loadModel(slow) {
    if (loadingModel) return;
    loadingModel = true;
    el.modelRow.hidden = false;
    el.modelSpinner.hidden = false;
    el.reload.disabled = true;
    el.modelName.textContent = 'Loading model…';
    try {
      if (slow) await delay(CFG.slowDelayMs);
      var name = await fetchModelName();
      if (name) {
        modelName = name;
        el.modelName.textContent = 'Model: ' + name;
      } else {
        hideModel();
      }
    } finally {
      el.modelSpinner.hidden = true;
      el.reload.disabled = false;
      loadingModel = false;
    }
  }

  async function refresh(slow) {
    if (refreshing) return;
    refreshing = true;
    el.statusText.textContent = 'Checking chat…';
    el.spinner.hidden = false;
    el.retry.disabled = true;
    el.retry.textContent = 'Retrying…';
    try {
      if (slow) await delay(CFG.slowDelayMs);
      ready = await checkHealth();
      el.statusText.textContent = ready ? '' : 'Chat not available';
      el.retry.hidden = ready;
      el.text.disabled = el.send.disabled = !ready;
      if (ready) await loadModel();
      else hideModel();
    } finally {
      el.spinner.hidden = true;
      el.retry.disabled = false;
      el.retry.textContent = 'Retry';
      refreshing = false;
    }
  }

  function addMsg(role, text) {
    var d = document.createElement('div');
    d.className = 'chat-msg';
    d.dataset.role = role;
    if (role === 'assistant' && text) renderMd(d, text);
    else d.textContent = text;
    el.log.appendChild(d);
    el.log.scrollTop = el.log.scrollHeight;
    return d;
  }

  function startThinking(bubble) {
    var dots = 1;
    bubble.textContent = 'Think.';
    thinkTimer = setInterval(function () {
      dots = dots % 3 + 1;
      bubble.textContent = 'Think' + new Array(dots + 1).join('.');
    }, CFG.thinkingMs);
  }

  function stopThinking() {
    if (thinkTimer) {
      clearInterval(thinkTimer);
      thinkTimer = null;
    }
  }

  function saveReply() {
    if (replySaved) return;
    replySaved = true;
    if (reply) history.push({ role: 'assistant', content: reply });
  }

  async function send() {
    var text = el.text.value.trim();
    if (!text || !ready || controller) return;
    el.text.value = '';
    addMsg('user', text);
    history.push({ role: 'user', content: text });
    var bubble = addMsg('assistant', '');
    reply = '';
    replySaved = false;
    controller = new AbortController();
    el.send.textContent = 'Stop';
    startThinking(bubble);
    saveState();
    try {
      var payload = {
        stream: true,
        messages: [{ role: 'system', content: getContext() }]
          .concat(history.slice(-MAX_TURNS * 2))
      };
      if (modelName) payload.model = modelName;
      var res = await fetch(BASE + CFG.completionsPath, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        signal: controller.signal,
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
              stopThinking();
              reply += delta;
              scheduleRender(bubble);
            }
          } catch (e) { /* partial JSON, ignore */ }
        }
      }
      saveReply();
    } catch (e) {
      stopThinking();
      if (e.name !== 'AbortError') {
        bubble.dataset.role = 'error';
        bubble.textContent = 'Chat failed: ' + e.message;
        refresh();
      } else {
        saveReply();
      }
    } finally {
      stopThinking();
      if (bubble.dataset.role === 'assistant') {
        if (reply) renderMd(bubble, reply); else bubble.textContent = '';
      }
      controller = null;
      el.send.textContent = 'Send';
      saveState();
    }
  }

  function setOpen(open) {
    el.panel.hidden = !open;
    document.body.classList.toggle('chat-open', open);
    if (open) refresh();
    saveState();
  }

  window.Chat = {
    init: function (opts) {
      getContext = opts.getContext;
      storageKey = opts.key || null;
      var state = loadState();
      if (state && Array.isArray(state.history)) {
        history = state.history.slice(-MAX_TURNS * 2);
      }
      ['panel', 'toggle', 'close', 'status', 'statusText', 'spinner', 'log',
       'text', 'send', 'retry', 'modelRow', 'modelName', 'modelSpinner', 'reload',
       'resize']
        .forEach(function (k) {
          el[k] = document.getElementById('chat' + k[0].toUpperCase() + k.slice(1));
        });
      applyChatWidth(state && typeof state.width === 'number' ? state.width : DEFAULT_CHAT_WIDTH);
      history.forEach(function (m) {
        if (m.role === 'user' || m.role === 'assistant') addMsg(m.role, m.content);
      });
      el.toggle.onclick = function () { setOpen(true); };
      el.close.onclick = function () { setOpen(false); };
      el.retry.onclick = function () { refresh(true); };
      el.reload.onclick = function () { loadModel(true); };
      el.log.addEventListener('click', function (e) {
        var a = e.target.closest && e.target.closest('a');
        if (!a) return;
        e.preventDefault();
        if (window.app && window.app.send) window.app.send('shell:open', { url: a.href });
      });
      el.resize.addEventListener('pointerdown', resizeDown);
      el.resize.addEventListener('pointermove', resizeMove);
      el.resize.addEventListener('pointerup', resizeUp);
      el.resize.addEventListener('pointercancel', resizeUp);
      el.resize.addEventListener('dblclick', function () {
        applyChatWidth(DEFAULT_CHAT_WIDTH);
        saveState();
      });
      window.addEventListener('resize', function () { applyChatWidth(chatWidth); });
      el.send.onclick = function () { controller ? controller.abort() : send(); };
      el.text.addEventListener('keydown', function (e) {
        if (e.key === 'Enter' && !e.shiftKey) {
          e.preventDefault();
          send();
        }
      });
      el.text.disabled = el.send.disabled = true;
      if (state && state.open) setOpen(true);
      window.addEventListener('beforeunload', function () {
        stopThinking();
        if (controller) {
          controller.abort();
          saveReply();
        }
        saveState();
      });
    }
  };
})();
