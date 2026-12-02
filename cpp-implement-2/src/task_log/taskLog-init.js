(function () {
  'use strict';

  var T = window.TaskLog;
  var $ = T.$, load = T.load;

  function refresh() {
    load().then(function (rows) {
      T.render(rows);
      if (window.app && window.app.reveal) window.app.reveal();
    });
  }

  $('range').addEventListener('click', function (event) {
    var button = event.target.closest('button');
    if (!button) return;
    T.setDays(+button.dataset.d);
    Array.from($('range').children).forEach(function (child) {
      child.classList.toggle('on', child === button);
    });
    refresh();
  });

  if (window.app && window.app.on) {
    window.app.on('task-log:refresh', refresh);
  }
  T.render([]);
  refresh();
})();
