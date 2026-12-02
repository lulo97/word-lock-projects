(function () {
  'use strict';

  var I = window.SpeakUIInternal;
  var CFG = I.CFG;

  function playSpeech(text, lang, button, stopAnimation, userInitiated) {
    return window.app.call('tts:speak', { text: text, lang: lang }).then(function (result) {
      if (I.isDisposed()) return;
      var base64 = result && result.ok ? result.wav : null;
      if (!base64) {
        // Automatic speech stays quiet on failure; user clicks report the error.
        if (userInitiated) I.showTtsMessage((result && result.error) || I.defaultError);
        return;
      }
      I.clearTtsMessage();
      I.audio.pause();
      I.audio.src = CFG.audioPrefix + base64;
      return I.audio.play();
    }).catch(function (error) {
      if (I.isDisposed()) return;
      console.error('TTS failed:', error);
      if (userInitiated) I.showTtsMessage(I.defaultError);
    }).then(function () {
      stopAnimation();
      if (!I.isDisposed()) I.restoreButton(button);
    });
  }

  function speak(text, lang, button, options) {
    if (I.isDisposed() || !button || I.activeButtons.has(button)) return;
    var userInitiated = Boolean(options && options.userInitiated);
    I.activeButtons.add(button);
    button.disabled = true;
    var stopAnimation = I.animate(button);
    I.setSpeechQueue(I.getSpeechQueue().then(function () {
      return playSpeech(text, lang, button, stopAnimation, userInitiated);
    }).catch(function (error) {
      if (!I.isDisposed()) console.error('Speech queue error:', error);
    }));
  }

  I.speak = speak;

  function createSpeakButton(text, lang) {
    var button = document.createElement('button');
    button.type = 'button';
    button.className = CFG.buttonClass;
    button.textContent = CFG.speakLabel;
    button.addEventListener('click', function () { speak(text, lang, button, { userInitiated: true }); });
    return button;
  }

  function bindSpeakButton(id, getText, lang) {
    var button = document.getElementById(id);
    if (!button) return;
    button.addEventListener('click', function () { speak(getText(), lang, button, { userInitiated: true }); });
  }

  function cleanup() {
    if (I.isDisposed()) return;
    I.dispose();
    I.audio.pause();
    I.audio.removeAttribute('src');
    I.audio.load();
    I.animations.forEach(function (timer) { clearInterval(timer); });
    I.animations.clear();
    I.activeButtons.forEach(I.restoreButton);
    I.activeButtons.clear();
  }

  window.addEventListener('pagehide', cleanup);
  window.addEventListener('beforeunload', cleanup);
  if (window.app && window.app.on) window.app.on('app:hide', cleanup);

  window.speakUI = { speak: speak, createSpeakButton: createSpeakButton, bindSpeakButton: bindSpeakButton, cleanup: cleanup };
})();
