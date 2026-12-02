// Load a random question and navigate to its result screen after one selection.
(function () {
  'use strict';

  var questionEl = document.getElementById('question');
  var optionsEl = document.getElementById('options');
  var copyButton = document.getElementById('copyQuestion');
  var copyStatus = document.getElementById('copyStatus');
  var currentMcq = null;
  var answered = false;

  async function loadMcq() {
    try {
      currentMcq = await window.app.call('mcq:getRandom');
    } catch (error) {
      currentMcq = null;
    }

    if (!currentMcq) {
      questionEl.textContent = 'No questions available';
      window.app.reveal();
      return;
    }

    questionEl.textContent = currentMcq.question;
    (currentMcq.answers || []).forEach(function (answer, index) {
      var button = document.createElement('button');
      button.type = 'button';
      button.className = 'mcq-option';
      var badge = document.createElement('span');
      badge.className = 'mcq-badge';
      badge.textContent = String.fromCharCode(65 + index);
      var label = document.createElement('span');
      label.textContent = answer;
      button.append(badge, label);
      button.addEventListener('click', function () { choose(index); });
      optionsEl.appendChild(button);
    });

    Chat.init({
      key: 'mcq-chat:' + String(currentMcq.id),
      getContext: function () {
        return window.appConfig.mcq.chatPrompt +
          'Question: ' + currentMcq.question + '\n' +
          'Options: ' + (currentMcq.answers || []).map(function (a, i) {
            return String.fromCharCode(65 + i) + '. ' + a;
          }).join(' | ');
      }
    });
    window.app.reveal();
  }

  copyButton.addEventListener('click', async function () {
    copyButton.blur();
    if (!currentMcq) return;

    var lines = [currentMcq.question];
    (currentMcq.answers || []).forEach(function (answer, index) {
      lines.push(String.fromCharCode(65 + index) + '. ' + answer);
    });

    var copied = await window.McqClipboard.copyText(lines.join('\n'));
    window.McqClipboard.showCopyStatus(copyStatus, copied ? 'Copied' : 'Copy failed', copied ? 'ok' : 'bad');
  });

  function choose(index) {
    if (answered || !currentMcq || index < 0 ||
        index >= (currentMcq.answers || []).length) return;
    answered = true;
    window.app.send('task:log', { task: 'mcq', ref: currentMcq.id, choice: index });
    optionsEl.dataset.locked = '';
    optionsEl.children[index].classList.add('is-picked');
    setTimeout(function () {
      window.location.href = 'mcqResult.html?id=' + encodeURIComponent(currentMcq.id) +
        '&selected=' + index;
    }, window.appConfig.mcq.navigationMs);
  }

  loadMcq();
})();
