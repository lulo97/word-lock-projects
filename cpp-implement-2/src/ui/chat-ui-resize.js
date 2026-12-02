(function () {
  'use strict';
  var S = window.ChatInternal;
  var el = S.el;

  S.maxChatWidth = function () {
    return Math.max(S.MIN_CHAT_WIDTH, Math.floor(window.innerWidth * S.MAX_CHAT_RATIO));
  };

  S.applyChatWidth = function (px) {
    S.chatWidth = Math.min(Math.max(px, S.MIN_CHAT_WIDTH), S.maxChatWidth());
    document.body.style.setProperty('--chat-width', S.chatWidth + 'px');
  };

  S.resizeDown = function (e) {
    if (e.button !== undefined && e.button !== 0) return;
    e.preventDefault();
    S.dragStart = { x: e.clientX, width: el.panel.getBoundingClientRect().width };
    el.resize.classList.add('is-dragging');
    document.body.classList.add('chat-resizing');
    try { el.resize.setPointerCapture(e.pointerId); }
    catch (err) { /* no capture */ }
  };

  S.resizeMove = function (e) {
    if (!S.dragStart) return;
    S.applyChatWidth(S.dragStart.width + (S.dragStart.x - e.clientX));
  };

  S.resizeUp = function (e) {
    if (!S.dragStart) return;
    S.dragStart = null;
    el.resize.classList.remove('is-dragging');
    document.body.classList.remove('chat-resizing');
    try { el.resize.releasePointerCapture(e.pointerId); }
    catch (err) { /* no capture */ }
    S.saveState();
  };
})();
