(function () {
  'use strict';

  var Y = window.WorkoutPose._yolo;
  var C = Y.C, CFG = C.CFG;

  Y.createSession = async function (preferredDevice, useCpuLerpEma, gpuName) {
    if (!window.ort) await Y.loadScript(C.ORT_SCRIPT);
    ort.env.wasm.wasmPaths = C.ORT_WASM_DIR;
    ort.env.wasm.numThreads = Math.min(CFG.maxThreads, navigator.hardwareConcurrency || 1);
    if (ort.env.webgpu) {
      ort.env.webgpu.powerPreference = preferredDevice === CFG.devices.igpu ? CFG.lowPower : CFG.highPerformance;
    }
    if (preferredDevice === CFG.devices.cpu || useCpuLerpEma) {
      var cpuSession = await ort.InferenceSession.create(C.MODEL_PATH, {
        executionProviders: [CFG.wasmProvider], graphOptimizationLevel: CFG.graphOptimizationLevel
      });
      var cpuDevice = useCpuLerpEma ? CFG.labels.cpuLerpEma : CFG.labels.cpu;
      console.log(useCpuLerpEma ? 'YOLO running on CPU with Lerp EMA' : 'YOLO running on CPU (wasm, selected in settings)');
      return { session: cpuSession, device: cpuDevice };
    }
    try {
      var gpuSession = await ort.InferenceSession.create(C.MODEL_PATH, {
        executionProviders: [CFG.webGpuProvider], graphOptimizationLevel: CFG.graphOptimizationLevel
      });
      var adapterLabel = await Y.describeAdapter(preferredDevice);
      var device;
      if (preferredDevice === CFG.devices.igpu) {
        device = adapterLabel ? 'iGPU (' + adapterLabel + ')' : CFG.labels.igpu;
      } else {
        var integratedPattern = new RegExp(CFG.integratedAdapterPattern, 'i');
        if (integratedPattern.test(adapterLabel)) console.warn('WebGPU selected an integrated adapter:', adapterLabel);
        device = adapterLabel ? 'GPU (' + adapterLabel + ')' : (gpuName ? 'GPU (' + gpuName + ')' : CFG.labels.gpu);
      }
      console.log('YOLO running on ' + device);
      return { session: gpuSession, device: device };
    } catch (gpuError) {
      console.warn('WebGPU failed, using CPU:', gpuError);
      var fallback = await ort.InferenceSession.create(C.MODEL_PATH, {
        executionProviders: [CFG.wasmProvider], graphOptimizationLevel: CFG.graphOptimizationLevel
      });
      console.log('YOLO running on ' + CFG.labels.wasmFallback);
      return { session: fallback, device: CFG.labels.wasmFallback };
    }
  };
})();
