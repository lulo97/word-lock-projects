// Load a random question and navigate to its result screen after one selection.
(function () {
  'use strict';

  var questionEl = document.getElementById('question');
  var optionsEl = document.getElementById('options');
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
    window.app.reveal();
  }

  function choose(index) {
    if (answered || !currentMcq || index < 0 ||
        index >= (currentMcq.answers || []).length) return;
    answered = true;
    optionsEl.dataset.locked = '';
    optionsEl.children[index].classList.add('is-picked');
    setTimeout(function () {
      window.location.href = 'mcqResult.html?id=' + encodeURIComponent(currentMcq.id) +
        '&selected=' + index;
    }, 400);
  }

  window.addEventListener('keydown', function (event) {
    var answers = currentMcq ? (currentMcq.answers || []) : [];
    var index = event.key >= '1' && event.key <= '9' ? Number(event.key) - 1
        : /^[a-d]$/i.test(event.key) ? event.key.toLowerCase().charCodeAt(0) - 97 : -1;
    if (index >= 0 && index < answers.length) choose(index);
  });

  loadMcq();
})();
