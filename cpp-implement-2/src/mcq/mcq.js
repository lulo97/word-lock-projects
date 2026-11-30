// Load a random question and navigate to its result screen after one selection.
(function () {
  'use strict';

  var questionEl = document.getElementById('question');
  var optionsEl = document.getElementById('options');
  var copyButton = document.getElementById('copyQuestion');
  var copyStatus = document.getElementById('copyStatus');
  var copyStatusTimer = null;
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
        return 'You are a tutor helping a learner understand a multiple-choice question. ' +
          'Be concise. Reply in the language the learner writes in. ' +
          'Do not reveal the correct answer.\n' +
          'Question: ' + currentMcq.question + '\n' +
          'Options: ' + (currentMcq.answers || []).map(function (a, i) {
            return String.fromCharCode(65 + i) + '. ' + a;
          }).join(' | ');
      }
    });
    window.app.reveal();
  }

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

  function showCopyStatus(message, state) {
    copyStatus.textContent = message;
    copyStatus.dataset.state = state;
    if (copyStatusTimer) clearTimeout(copyStatusTimer);
    copyStatusTimer = setTimeout(function () {
      copyStatus.textContent = '';
      delete copyStatus.dataset.state;
      copyStatusTimer = null;
    }, 1800);
  }

  copyButton.addEventListener('click', async function () {
    copyButton.blur();
    if (!currentMcq) return;

    var lines = [currentMcq.question];
    (currentMcq.answers || []).forEach(function (answer, index) {
      lines.push(String.fromCharCode(65 + index) + '. ' + answer);
    });

    var copied = await copyText(lines.join('\n'));
    showCopyStatus(copied ? 'Copied' : 'Copy failed', copied ? 'ok' : 'bad');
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
    }, 400);
  }

  loadMcq();
})();
