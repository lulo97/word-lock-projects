(function () {
  'use strict';

  var $ = function (id) { return document.getElementById(id);
  };

  function load() {
    if (!window.app || !window.app.call) return Promise.resolve([]);
    return window.app.call('english-word-log:today')
      .then(function (rows) { return Array.isArray(rows) ? rows : []; })
      .catch(function () { return []; });
  }

  function escapeHtml(text) {
    return String(text)
      .replace(/&/g, '&amp;')
      .replace(/</g, '&lt;')
      .replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;');
  }

  function render(rows) {
    var total = rows.length;
    $('wordCount').textContent = total === 1 ? '1 word' : total + ' words';

    $('rows').innerHTML = total ? rows.map(function (row) {
      return (
        '<tr>' +
          '<td class="n id-cell">' + escapeHtml(row.id) + '</td>' +
          '<td class="word-cell">' + escapeHtml(row.word) + '</td>' +
          '<td class="n attempts-cell"><span class="attempt-pill">' + escapeHtml(row.attempts) + '</span></td>' +
        '</tr>'
      );
    }).join('') : '<tr><td colspan="3" class="empty">No English words logged today</td></tr>';
  }

  function refresh() {
    load().then(function (rows) {
      render(rows);
      if (window.app && window.app.reveal) window.app.reveal();
    });
  }

  if (window.app && window.app.on) {
    window.app.on('english-word-log:refresh', refresh);
  }

  render([]);
  refresh();
})();