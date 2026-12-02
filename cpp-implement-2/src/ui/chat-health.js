(function () {
  'use strict';
  var S = window.ChatInternal;
  var CFG = S.CFG, el = S.el;

  S.checkHealth = async function () {
    var req = S.withTimeout(CFG.timeoutMs);
    try {
      var res = await fetch(S.BASE + CFG.healthPath, { signal: req.signal });
      var json = await res.json();
      return res.ok && json.status === CFG.statusOk;
    } catch (e) {
      return false;
    } finally {
      req.done();
    }
  };

  S.fetchModelName = async function () {
    var req = S.withTimeout(CFG.timeoutMs);
    try {
      var res = await fetch(S.BASE + CFG.modelsPath, { signal: req.signal });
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
  };

  S.hideModel = function () {
    S.modelName = null;
    el.modelName.textContent = '';
    el.modelRow.hidden = true;
  };

  S.loadModel = async function (slow) {
    if (S.loadingModel) return;
    S.loadingModel = true;
    el.modelRow.hidden = false;
    el.modelSpinner.hidden = false;
    el.reload.disabled = true;
    el.modelName.textContent = 'Loading model…';
    try {
      if (slow) await S.delay(CFG.slowDelayMs);
      var name = await S.fetchModelName();
      if (name) {
        S.modelName = name;
        el.modelName.textContent = 'Model: ' + name;
      } else {
        S.hideModel();
      }
    } finally {
      el.modelSpinner.hidden = true;
      el.reload.disabled = false;
      S.loadingModel = false;
    }
  };

  S.refresh = async function (slow) {
    if (S.refreshing) return;
    S.refreshing = true;
    el.statusText.textContent = 'Checking chat…';
    el.spinner.hidden = false;
    el.retry.disabled = true;
    el.retry.textContent = 'Retrying…';
    try {
      if (slow) await S.delay(CFG.slowDelayMs);
      S.ready = await S.checkHealth();
      el.statusText.textContent = S.ready ? '' : 'Chat not available';
      el.retry.hidden = S.ready;
      el.text.disabled = el.send.disabled = !S.ready;
      if (S.ready) await S.loadModel();
      else S.hideModel();
    } finally {
      el.spinner.hidden = true;
      el.retry.disabled = false;
      el.retry.textContent = 'Retry';
      S.refreshing = false;
    }
  };
})();
