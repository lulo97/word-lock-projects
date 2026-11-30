// Evaluate the selected answer against the stored question and exit on Enter.
(function () {
  'use strict';

  var resultEl = document.getElementById('result');
  var questionEl = document.getElementById('question');
  var answersEl = document.getElementById('answers');
  var explanationEl = document.getElementById('explanation');

  function row(index, state, tag, answers) {
    if (index < 0 || index >= answers.length) return;
    var item = document.createElement('div');
    item.className = 'mcq-option mcq-row';
    item.dataset.state = state;
    var badge = document.createElement('span');
    badge.className = 'mcq-badge';
    badge.textContent = String.fromCharCode(65 + index);
    var text = document.createElement('span');
    text.textContent = answers[index];
    var label = document.createElement('span');
    label.className = 'mcq-tag';
    label.textContent = tag;
    item.append(badge, text, label);
    answersEl.appendChild(item);
  }

  async function loadResult() {
    var params = new URLSearchParams(window.location.search);
    var idParam = params.get('id');
    var id = Number(idParam);
    var selected = Number(params.get('selected'));
    var mcq = null;
    try {
      mcq = await window.app.call('mcq:get', { value: String(id) });
    } catch (error) {
      mcq = null;
    }

    if (!mcq) {
      resultEl.textContent = 'Question not found';
      resultEl.dataset.state = 'bad';
      window.app.reveal();
      return;
    }

    var answers = mcq.answers || [];
    var valid = selected >= 0 && selected < answers.length;
    var correct = valid && selected === mcq.correct_answer_idx;

    resultEl.textContent = correct ? '✓ Correct' : '✗ Wrong';
    resultEl.dataset.state = correct ? 'ok' : 'bad';
    questionEl.textContent = mcq.question;

    if (!correct && valid) row(selected, 'bad', 'Your answer', answers);
    row(mcq.correct_answer_idx, 'ok', correct ? 'Your answer' : 'Correct', answers);

    if (mcq.explanation) {
      document.getElementById('explanationText').textContent = mcq.explanation;
      explanationEl.hidden = false;
    }

    Chat.init({
      key: 'mcq-chat:' + idParam,
      getContext: function () {
        return 'You are a tutor helping a learner understand a multiple-choice question. ' +
          'Be concise. Reply in the language the learner writes in.\n' +
          'Question: ' + mcq.question + '\n' +
          'Options: ' + answers.map(function (a, i) { return String.fromCharCode(65 + i) + '. ' + a; }).join(' | ') + '\n' +
          'Correct answer: ' + String.fromCharCode(65 + mcq.correct_answer_idx) + '\n' +
          'Learner chose: ' + (valid ? String.fromCharCode(65 + selected) : 'nothing') + '\n' +
          'Explanation: ' + (mcq.explanation || 'none');
      }
    });
    window.app.reveal();
  }

  window.addEventListener('keydown', function (event) {
    if (event.target.closest && event.target.closest('#chatPanel')) return;
    if (event.key === 'Enter') {
      event.preventDefault();
      window.app.exitTask();
    }
  });

  loadResult();
})();
