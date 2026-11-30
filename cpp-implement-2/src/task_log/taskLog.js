// Task log dashboard backed by the host's report:daily query.
(function () {
  'use strict';

  var TASKS = {
    english: ['English word', 'word'], japanese: ['Japanese word', 'word'],
    alphabet: ['Japanese draw', 'char'], mcq: ['Multiple choice', 'question'],
    squat: ['Squat', 'rep'], dumbbell: ['Dumbbell', 'rep']
  };
  var ORDER = Object.keys(TASKS);
  var days = 7;
  var $ = function (id) { return document.getElementById(id); };

  function meta(task) { return TASKS[task] || [task, 'item']; }
  function color(task) { return 'var(--t-' + task + ')'; }

  function load() {
    if (!window.app || !window.app.call) return Promise.resolve([]);
    return window.app.call('report:daily', { days: days })
      .then(function (rows) { return Array.isArray(rows) ? rows : []; })
      .catch(function () { return []; });
  }

  function fmtDay(value) {
    var text = String(value || '');
    if (text.length !== 8) return text;
    var date = new Date(+text.slice(0, 4), +text.slice(4, 6) - 1, +text.slice(6, 8));
    return date.toLocaleDateString('en-GB', { weekday: 'short', day: 'numeric', month: 'short' });
  }

  function render(rows) {
    var list = Array.from(new Set(rows.map(function (row) { return row.day; })))
      .filter(Boolean).sort().reverse();
    var byDay = {};
    rows.forEach(function (row) { (byDay[row.day] = byDay[row.day] || []).push(row); });

    var sum = function (key) {
      return rows.reduce(function (total, row) { return total + (row[key] || 0); }, 0);
    };
    var mcqItems = rows.filter(function (row) { return row.task === 'mcq'; })
      .reduce(function (total, row) { return total + row.items; }, 0);
    var mcqWrong = rows.filter(function (row) { return row.task === 'mcq'; })
      .reduce(function (total, row) { return total + row.wrong; }, 0);
    var accuracy = mcqItems
      ? Math.round((mcqItems - mcqWrong) / mcqItems * 100) + '%' : '-';
    var reps = rows.filter(function (row) { return meta(row.task)[1] === 'rep'; })
      .reduce(function (total, row) { return total + row.items; }, 0);

    $('cards').innerHTML = [
      ['Finished tasks', sum('sessions'), list.length + ' active day(s)'],
      ['Total units', sum('items'), 'words, reps, answers'],
      ['MCQ accuracy', accuracy, mcqWrong + ' wrong of ' + mcqItems],
      ['Reps', reps, 'squat + dumbbell']
    ].map(function (card) {
      return '<div class="panel card"><small>' + card[0] + '</small><b>' + card[1] +
             '</b><span>' + card[2] + '</span></div>';
    }).join('');

    $('legend').innerHTML = ORDER.map(function (task) {
      return '<span><i class="dot" style="background:' + color(task) + '"></i>' +
             meta(task)[0] + '</span>';
    }).join('');

    var ascending = list.slice().reverse(), max = 1;
    ascending.forEach(function (day) {
      max = Math.max(max, byDay[day].reduce(function (total, row) {
        return total + row.sessions;
      }, 0));
    });
    $('chart').innerHTML = ascending.length ? ascending.map(function (day) {
      var total = 0;
      var segments = byDay[day].map(function (row) {
        total += row.sessions;
        return '<i title="' + meta(row.task)[0] + ': ' + row.sessions +
               '" style="height:' + (row.sessions / max * 110) +
               'px;background:' + color(row.task) + '"></i>';
      }).join('');
      return '<div class="col"><u>' + total + '</u><div class="stack">' + segments +
             '</div><em>' + fmtDay(day).replace(/^(\w+) (\d+).*/, '$1 $2') + '</em></div>';
    }).join('') : '<div class="empty" style="width:100%">No data</div>';

    $('rows').innerHTML = list.length ? list.map(function (day) {
      var head = '<tr class="day"><td colspan="4">' + fmtDay(day) + '</td></tr>';
      var body = byDay[day].sort(function (a, b) {
        return ORDER.indexOf(a.task) - ORDER.indexOf(b.task);
      }).map(function (row) {
        var note = '';
        if (row.task === 'dumbbell') {
          note = '<span class="pill">L ' + row.left + '</span><span class="pill">R ' +
                 row.right + '</span>';
        } else if (row.task === 'mcq') {
          note = '<span class="pill ok">' + (row.items - row.wrong) +
                 ' right</span><span class="pill bad">' + row.wrong + ' wrong</span>';
        }
        return '<tr><td><span class="tag"><i class="dot" style="background:' +
               color(row.task) + '"></i>' + meta(row.task)[0] + '</span></td><td class="n">' +
               row.sessions + '</td><td class="n">' + row.items + ' ' + meta(row.task)[1] +
               (row.items === 1 ? '' : 's') + '</td><td>' + note + '</td></tr>';
      }).join('');
      return head + body;
    }).join('') : '<tr><td colspan="4" class="empty">Nothing logged in this range</td></tr>';
  }

  function refresh() {
    load().then(function (rows) {
      render(rows);
      if (window.app && window.app.reveal) window.app.reveal();
    });
  }

  $('range').addEventListener('click', function (event) {
    var button = event.target.closest('button');
    if (!button) return;
    days = +button.dataset.d;
    Array.from($('range').children).forEach(function (child) {
      child.classList.toggle('on', child === button);
    });
    refresh();
  });

  if (window.app && window.app.on) {
    window.app.on('task-log:refresh', refresh);
  }
  render([]);
  refresh();
})();
