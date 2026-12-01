@echo off
setlocal

cd /d "%~dp0"

set "CMAKE_EXE="
for /f "delims=" %%i in ('where cmake 2^>nul') do if not defined CMAKE_EXE set "CMAKE_EXE=%%i"
if not defined CMAKE_EXE set "CMAKE_EXE=D:\Programs\cmake-4.3.3-windows-x86_64\cmake-4.3.3-windows-x86_64\bin\cmake.exe"

if not exist "%CMAKE_EXE%" (
    echo CMake was not found on PATH or at the configured fallback path.
    exit /b 1
)

rem 1. Auto-detect Visual Studio installation using vswhere.exe
set "VS_PATH="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSWHERE%" (
    for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
        set "VS_PATH=%%i"
    )
)
if not defined VS_PATH set "VS_PATH=C:\Program Files\Microsoft Visual Studio\18\Community"

rem 2. Initialize MSVC x64 compiler environment (set outside parentheses!)
set "VCVARS=%VS_PATH%\VC\Auxiliary\Build\vcvars64.bat"
if not defined VSCMD_VER (
    if exist "%VCVARS%" (
        call "%VCVARS%" >nul
    ) else (
        echo Could not find vcvars64.bat at: "%VCVARS%"
        exit /b 1
    )
)

rem 3. Ensure Ninja is available (falls back to VS bundled Ninja)
set "NINJA_EXE="
for /f "delims=" %%i in ('where ninja 2^>nul') do if not defined NINJA_EXE set "NINJA_EXE=%%i"
if not defined NINJA_EXE set "NINJA_EXE=%VS_PATH%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"

if not exist "%NINJA_EXE%" (
    echo Ninja was not found on PATH or at: "%NINJA_EXE%"
    exit /b 1
)

rem 4. Locate vcpkg toolchain
set "TOOLCHAIN=%VS_PATH%\VC\vcpkg\scripts\buildsystems\vcpkg.cmake"
if defined VCPKG_ROOT set "TOOLCHAIN=%VCPKG_ROOT%/scripts/buildsystems/vcpkg.cmake"
if not defined VCPKG_ROOT if defined VSINSTALLDIR set "TOOLCHAIN=%VSINSTALLDIR%VC\vcpkg\scripts\buildsystems\vcpkg.cmake"

rem 5. Configure CMake with Ninja (only when the build dir is missing;
rem    Ninja re-runs CMake automatically when CMakeLists.txt changes)
if not exist "build\build.ninja" (
    if not exist "%TOOLCHAIN%" (
        echo vcpkg toolchain was not found: %TOOLCHAIN%
        echo Install vcpkg dependencies or set VCPKG_ROOT before first build.
        exit /b 1
    )

    echo Configuring build with Ninja...
    "%CMAKE_EXE%" -S . -B build -G Ninja ^
        "-DCMAKE_MAKE_PROGRAM=%NINJA_EXE%" ^
        -DCMAKE_BUILD_TYPE=Release ^
        "-DCMAKE_TOOLCHAIN_FILE=%TOOLCHAIN%" ^
        -DVCPKG_TARGET_TRIPLET=x64-windows
    if errorlevel 1 exit /b 1
)

echo Building PomodoroLockCpp (Release)...
set "BUILD_LOG=%TEMP%\pomodorolock_build_%RANDOM%.txt"
"%CMAKE_EXE%" --build build > "%BUILD_LOG%" 2>&1
set "BUILD_RC=%ERRORLEVEL%"
type "%BUILD_LOG%"
if not "%BUILD_RC%"=="0" (
    del "%BUILD_LOG%" >nul 2>&1
    exit /b %BUILD_RC%
)

rem A new tests/*.cpp file makes CMake regenerate the projects mid-build; the
rem newly added test target only appears in the next build invocation.
findstr /C:"GLOB mismatch" /C:"Re-running CMake" "%BUILD_LOG%" >nul
if not errorlevel 1 (
    echo Test sources changed; rebuilding with regenerated projects...
    "%CMAKE_EXE%" --build build
    if errorlevel 1 (
        del "%BUILD_LOG%" >nul 2>&1
        exit /b 1
    )
)
del "%BUILD_LOG%" >nul 2>&1

echo.
echo Build complete: build\PomodoroLockCpp.exe
exit /b 0