// Task log dashboard backed by the host's report:daily query.
(function () {
  'use strict';

  var CFG = window.appConfig.taskLog;
  var TASKS = CFG.tasks;
  var ORDER = Object.keys(TASKS);
  var days = CFG.days;
  var $ = function (id) { return document.getElementById(id);
  };

  function meta(task) { return TASKS[task] || [task, 'item'];
  }
  function color(task) { return 'var(--t-' + task + ')';
  }

  function load() {
    if (!window.app || !window.app.call) return Promise.resolve([]);
    return window.app.call('report:daily', { days: days })
      .then(function (rows) { return Array.isArray(rows) ? rows : []; })
      .catch(function () { return []; });
  }

  function fmtDay(value) {
    var text = String(value || '');
    if (text.length !== CFG.dateLength) return text;
    var date = new Date(+text.slice(0, 4), +text.slice(4, 6) - 1, +text.slice(6, 8));
    return date.toLocaleDateString(CFG.locale, { weekday: 'short', day: 'numeric', month: 'short' });
  }

  window.TaskLog = {
    CFG: CFG, TASKS: TASKS, ORDER: ORDER, $: $,
    meta: meta, color: color, load: load, fmtDay: fmtDay,
    getDays: function () { return days;
    },
    setDays: function (value) { days = value;
    }
  };
})();
