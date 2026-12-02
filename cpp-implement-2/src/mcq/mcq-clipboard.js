(function () {
  'use strict';

  var copyStatusTimer = null;

  async function copyText(text) {
    if (navigator.clipboard && navigator.clipboard.writeText) {
      try {
        await navigator.clipboard.writeText(text);
        return true;
      } catch (error) {
        // WebView2 can reject the async path; fall back to the legacy copy.
      }
    }

    var textarea = document.createElement('textarea');
    textarea.value = text;
    textarea.setAttribute('readonly', '');
    textarea.style.position = 'fixed';
    textarea.style.opacity = '0';
    document.body.appendChild(textarea);
    textarea.select();
    var copied = false;
    try {
      copied = document.execCommand('copy');
    } catch (error) {
      copied = false;
    }
    textarea.remove();
    return copied;
  }

  function showCopyStatus(copyStatus, message, state) {
    copyStatus.textContent = message;
    copyStatus.dataset.state = state;
    if (copyStatusTimer) clearTimeout(copyStatusTimer);
    copyStatusTimer = setTimeout(function () {
      copyStatus.textContent = '';
      delete copyStatus.dataset.state;
      copyStatusTimer = null;
    }, window.appConfig.mcq.copyStatusMs);
  }

  window.McqClipboard = { copyText: copyText, showCopyStatus: showCopyStatus };
})();
