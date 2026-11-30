// Floating calorie deduction shown when a dumbbell or squat rep is completed.
// Purely cosmetic: the value comes from the shared config (settings:get) and
// is never stored or used for real calorie tracking.
(function () {
  'use strict';

  var CAL = window.appConfig.calorie;
  var CONFIG = {
    durationMs: CAL.durationMs,
    kcalPerRep: CAL.kcalPerRep       // fallback; config value is loaded from the host
  };

  // Exposed for runtime tests and for callers that want the cosmetic value.
  var observed = {
    count: 0,
    lastText: '',
    positions: [],
    lastHostId: null
  };
  window.__caloriePopup = observed;

  if (window.app && window.app.call) {
    window.app.call('settings:get').then(function (settings) {
      if (settings && typeof settings.caloriePerRep === 'number' &&
          isFinite(settings.caloriePerRep) && settings.caloriePerRep > 0) {
        CONFIG.kcalPerRep = settings.caloriePerRep;
        window.WorkoutPose.caloriePerRep = CONFIG.kcalPerRep;
      }
    }).catch(function () { /* keep the configured fallback */ });
  }

  function cameraHost() {
    var camera = document.getElementById('camera');
    return (camera && camera.parentElement) || document.body;
  }

  function formatKcal(value) {
    var rounded = Math.round(value * CAL.roundFactor) / CAL.roundFactor;
    return rounded.toFixed(CAL.decimalPlaces);
  }

  // Show a popup inside the camera region. Repeated calls create independent
  // popups, so a fast second rep never cancels the first one's animation.
  function show(options) {
    options = options || {};
    var host = options.container || cameraHost();
    if (!host) return null;

    var duration = typeof options.duration === 'number' ? options.duration
                                                        : CONFIG.durationMs;
    var kcal = typeof options.kcal === 'number' ? options.kcal : CONFIG.kcalPerRep;

    var element = document.createElement('div');
    element.className = 'calorie-popup';
    element.textContent = '- ' + formatKcal(kcal) + ' kcal';
    element.setAttribute('data-calorie', String(formatKcal(kcal)));

    // Randomised, but kept inside the central part of the camera region so the
    // text is always near the middle and readable from a distance.
    var rect = host.getBoundingClientRect ? host.getBoundingClientRect() : null;
    var width = rect && rect.width ? rect.width : (host.clientWidth || CAL.fallbackWidth);
    var height = rect && rect.height ? rect.height : (host.clientHeight || CAL.fallbackHeight);
    var x = width * (CAL.positionStart + Math.random() * CAL.positionRange);
    var y = height * (CAL.positionStart + Math.random() * CAL.positionRange);

    element.style.left = x.toFixed(1) + 'px';
    element.style.top = y.toFixed(1) + 'px';
    element.style.animationDuration = duration + 'ms';
    host.appendChild(element);

    observed.count += 1;
    observed.lastText = element.textContent;
    observed.lastHostId = host.id || null;
    observed.positions.push({ x: x, y: y });

    var remove = function () {
      if (element.parentNode) element.parentNode.removeChild(element);
    };
    element.addEventListener('animationend', remove, { once: true });
    setTimeout(remove, duration + CAL.cleanupGraceMs);
    return element;
  }

  window.WorkoutPose = window.WorkoutPose || {};
  window.WorkoutPose.showCaloriePopup = show;
  window.WorkoutPose.caloriePerRep = CONFIG.kcalPerRep;
})();
