// Shared YOLO11-Pose engine for workout tasks (dumbbell and squat).
// Runs via onnxruntime-web (WebGPU, with a WASM/CPU fallback).
// Exposes all 17 keypoints plus the arm-angle results on window.WorkoutPose.
(function () {
  'use strict';

  var CFG = window.appConfig.yolo;
  var C = {
    CFG: CFG,
    MODEL_PATH: CFG.modelPath,
    ORT_SCRIPT: new URL(CFG.ortScript, document.baseURI).href,
    ORT_WASM_DIR: new URL(CFG.ortWasmDir, document.baseURI).href,
    WORKER_SCRIPT: CFG.workerScript ? new URL(CFG.workerScript, document.baseURI).href : '',
    WORKER_MODEL_PATH: new URL(CFG.modelPath, document.baseURI).href,
    IMG_SIZE: CFG.imgSize,
    CONF_PERSON: CFG.confPerson,
    CONF_KP: CFG.confKp,
    MIN_CUTOFF: CFG.minCutoff,
    BETA: CFG.beta,
    ARMS: CFG.arms
  };

  var OneEuro = window.WorkoutPose.OneEuro;

  function loadScript(src) {
    return new Promise(function (resolve, reject) {
      var s = document.createElement('script');
      s.src = src;
      s.onload = resolve;
      s.onerror = function () { reject(new Error('Cannot load ' + src));
      };
      document.head.appendChild(s);
    });
  }

  async function getPreferredDevice() {
    try {
      var settings = await window.app.call('settings:get');
      if (settings && (settings.yoloDevice === CFG.devices.cpu ||
            settings.yoloDevice === CFG.devices.cpuLerpEma ||
            settings.yoloDevice === CFG.devices.igpu)) {
        return settings.yoloDevice;
      }
    } catch (e) { /* keep the GPU default */ }
    return CFG.devices.gpu;
  }

  async function getGpuName() {
    try {
      var settings = await window.app.call('settings:get');
      if (settings && settings.gpuName) return settings.gpuName;
    } catch (e) { /* keep the generic GPU label */ }
    return '';
  }

  async function describeAdapter(preferredDevice) {
    var adapter = ort.env.webgpu && ort.env.webgpu.adapter;
    if (!adapter && navigator.gpu) {
      try {
        adapter = await navigator.gpu.requestAdapter({
          powerPreference: preferredDevice === CFG.devices.igpu ? CFG.lowPower : CFG.highPerformance
        });
      } catch (e) { return '';
      }
    }
    if (!adapter) return '';
    try {
      var info = adapter.info || (adapter.requestAdapterInfo ? await adapter.requestAdapterInfo() : null);
      return (info && (info.description || info.device || info.vendor || info.architecture)) || '';
    } catch (e) { return '';
    }
  }

  function emptyResult() { return { left: null, right: null, keypoints: null };
  }

  window.WorkoutPose = window.WorkoutPose || {};
  window.WorkoutPose._yolo = {
    C: C, OneEuro: OneEuro, loadScript: loadScript,
    getPreferredDevice: getPreferredDevice, getGpuName: getGpuName,
    describeAdapter: describeAdapter, emptyResult: emptyResult
  };
  window.WorkoutPose.getPreferredDevice = getPreferredDevice;
})();
