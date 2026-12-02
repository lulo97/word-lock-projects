// Sequential speech queue with button animation and spam-click protection.
(function () {
  'use strict';

  var CFG = window.appConfig.tts;
  var audio = new Audio();
  var activeButtons = new Set();
  var animations = new Set();
  var animationSteps = CFG.animationSteps;
  var statusId = CFG.statusId;
  var defaultError = CFG.defaultError;
  var speechQueue = Promise.resolve();
  var disposed = false;

  function getStatusEl() {
    var statusEl = document.getElementById(statusId);
    if (statusEl) return statusEl;
    statusEl = document.createElement('p');
    statusEl.id = statusId;
    statusEl.setAttribute('role', 'status');
    statusEl.setAttribute('aria-live', 'polite');
    statusEl.className = 'ui-feedback text-center';
    statusEl.dataset.state = 'bad';
    var mainEl = document.querySelector('main');
    (mainEl || document.body).prepend(statusEl);
    return statusEl;
  }

  function showTtsMessage(message) { if (!disposed) getStatusEl().textContent = message;
  }
  function clearTtsMessage() { var statusEl = document.getElementById(statusId);
  if (statusEl) statusEl.textContent = '';
  }
  function restoreButton(button) {
    if (!button) return;
    activeButtons.delete(button);
    button.textContent = CFG.speakLabel;
    button.disabled = false;
  }
  function animate(button) {
    if (!button) return function () {};
    var step = 0;
    button.textContent = animationSteps[step];
    var timer = setInterval(function () {
      step = (step + 1) % animationSteps.length;
      button.textContent = animationSteps[step];
    }, CFG.animationMs);
    animations.add(timer);
    return function () { clearInterval(timer);
    animations.delete(timer);
    };
  }

  window.SpeakUIInternal = {
    CFG: CFG, audio: audio, activeButtons: activeButtons, animations: animations,
    speechQueue: speechQueue, defaultError: defaultError,
    getSpeechQueue: function () { return speechQueue;
    },
    setSpeechQueue: function (q) { speechQueue = q;
    },
    showTtsMessage: showTtsMessage, clearTtsMessage: clearTtsMessage,
    restoreButton: restoreButton, animate: animate,
    isDisposed: function () { return disposed;
    },
    dispose: function () { disposed = true;
    }
  };
})();
