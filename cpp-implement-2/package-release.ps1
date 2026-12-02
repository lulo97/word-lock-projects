$ErrorActionPreference = 'Stop'

$root = $PSScriptRoot
Set-Location $root

# Ninja is a single-config generator: output goes straight into build\
$source = Join-Path $root 'build'

# A leftover Visual Studio-generator cache would make Ninja fail or produce
# output in build\Release again, so catch it early.
$cache = Join-Path $source 'CMakeCache.txt'
if (Test-Path -LiteralPath $cache) {
    $gen = Select-String -LiteralPath $cache -Pattern '^CMAKE_GENERATOR:INTERNAL=(.*)$' |
           ForEach-Object { $_.Matches[0].Groups[1].Value }
    if ($gen -and $gen -ne 'Ninja') {
        throw "build\ was configured with '$gen'. Delete the build folder so it can be reconfigured with Ninja."
    }
}

Write-Host 'Building Release (Ninja)...'
& cmd.exe /c 'build.bat'
if ($LASTEXITCODE -ne 0) {
    throw "Build failed with exit code $LASTEXITCODE."
}

$releaseRoot = Join-Path $root 'release'
$packageDir = Join-Path $releaseRoot 'PomodoroLockCpp'

if (Test-Path -LiteralPath $packageDir) {
    Remove-Item -LiteralPath $packageDir -Recurse -Force
}
New-Item -ItemType Directory -Force -Path $packageDir | Out-Null

# Top-level files in build\ are app assets/runtime DLLs mixed with CMake/Ninja
# build artifacts. Exclude the build artifacts (and test binaries).
# WebView2 user-data folders are intentionally excluded.
$excludeNames = @(
    'mainScreens.html',
    'build.ninja',
    'CMakeCache.txt',
    'cmake_install.cmake',
    'compile_commands.json',
    'install_manifest.txt',
    '.ninja_deps',
    '.ninja_log',
    '.gitignore'
)
$excludePatterns = @('*.lib', '*.exp', '*.pdb', '*.ilk', '*.obj', '*.log', '*Test*.exe', '*test*.exe')

Get-ChildItem -LiteralPath $source -File -Force |
    Where-Object {
        $name = $_.Name
        ($excludeNames -notcontains $name) -and
        -not ($excludePatterns | Where-Object { $name -like $_ })
    } |
    ForEach-Object {
        Copy-Item -LiteralPath $_.FullName -Destination $packageDir -Force
    }

Copy-Item -LiteralPath (Join-Path $source 'mediapipe') `
          -Destination (Join-Path $packageDir 'mediapipe') -Recurse -Force

Copy-Item -LiteralPath (Join-Path $source 'onnxruntime') `
          -Destination (Join-Path $packageDir 'onnxruntime') -Recurse -Force

# Workout scripts live in per-task folders next to the HTML pages.
foreach ($folder in @('workout', 'dumbbell', 'squat')) {
    Copy-Item -LiteralPath (Join-Path $source $folder) `
              -Destination (Join-Path $packageDir $folder) -Recurse -Force
}

# MSVC runtime DLLs are bundled so the target PC does not need a C++ redistributable.
foreach ($dll in @('msvcp140.dll', 'vcruntime140.dll', 'vcruntime140_1.dll')) {
    $systemDll = Join-Path $env:WINDIR "System32\$dll"
    if (Test-Path -LiteralPath $systemDll) {
        Copy-Item -LiteralPath $systemDll -Destination $packageDir -Force
    } else {
        Write-Warning "$dll was not found in System32. The target PC may need the VC++ 2015-2022 x64 redistributable."
    }
}

$required = @(
    'PomodoroLockCpp.exe',
    'WebView2Loader.dll',
    'sqlite3.dll',
    'pose_landmarker_heavy.task',
    'mediapipe\vision_bundle.mjs',
    'mediapipe\wasm\vision_wasm_internal.wasm',
    'workout\workout-pose.js',
    'workout\cpu-lerp-ema.js',
    'workout\workout-info.js',
    'workout\calorie-popup.js',
    'workout\yolo-tracker.js',
    'workout\yolo-worker.js',
    'dumbbell\rep-counter.js',
    'dumbbell\overlay.js',
    'dumbbell\pose-tracker.js',
    'dumbbell\pose-select.js',
    'dumbbell\dumbbell.js',
    'squat\squat-counter.js',
    'squat\squat.js',
    'yolo11n-pose-img-size-320.onnx',
    'marked.min.js',
    'purify.min.js',
    'onnxruntime\ort.wasm.min.js',
    'onnxruntime\ort.webgpu.min.js',
    'onnxruntime\ort-wasm-simd-threaded.mjs',
    'onnxruntime\ort-wasm-simd-threaded.wasm',
    'onnxruntime\ort-wasm-simd-threaded.jsep.mjs',
    'onnxruntime\ort-wasm-simd-threaded.jsep.wasm',
    'msvcp140.dll',
    'vcruntime140.dll',
    'vcruntime140_1.dll'
)
foreach ($relative in $required) {
    $candidate = Join-Path $packageDir $relative
    if (-not (Test-Path -LiteralPath $candidate)) {
        throw "Missing required release file: $relative"
    }
}

$readme = @'
PomodoroLockCpp - Windows 11 x64
================================

1. Keep ALL files in this folder together.
2. Run PomodoroLockCpp.exe.
3. No C++ compiler, Python, Node.js or npm is needed on this computer.

Requirements:
- Microsoft Edge WebView2 Runtime. It is preinstalled on most Windows 11 PCs.
  If WebView2 fails to start, install "Microsoft Edge WebView2 Runtime"
  (Evergreen Runtime Bootstrapper, x64) and run the app again.
- A webcam if you want to use the dumbbell or squat workout. Allow camera
  access when Windows asks. Workout pages are served from https://app/, a
  secure origin.

Do not copy only PomodoroLockCpp.exe: the HTML/CSS/JS, MediaPipe WebAssembly,
pose_landmarker_heavy.task, yolo11n-pose-img-size-320.onnx, the onnxruntime folder and the
DLLs must stay next to the executable.
'@
Set-Content -LiteralPath (Join-Path $packageDir 'README.txt') -Value $readme -Encoding UTF8

$zip = Join-Path $releaseRoot 'PomodoroLockCpp-win11-x64.zip'
if (Test-Path -LiteralPath $zip) {
    Remove-Item -LiteralPath $zip -Force
}
Compress-Archive -Path $packageDir -DestinationPath $zip -CompressionLevel Optimal

Write-Host ''
Write-Host "Release folder: $packageDir"
Write-Host "Release zip:    $zip"
Write-Host 'Copy the whole folder, or extract the zip, on your friend''s Windows 11 PC.'