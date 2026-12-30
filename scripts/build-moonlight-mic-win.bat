@echo off
rem moonlight-mic - local Windows x64 release build (no MSI, no signing).
rem
rem Produces a portable Moonlight folder and zip under <repo>\build\.
rem
rem Requirements:
rem   - Qt 6.x msvc2022_64. Default: C:\Qt\6.12.1\msvc2022_64. Override with QT_DIR.
rem   - Visual Studio 2022 (Community or Build Tools) with the C++ workload,
rem     located automatically through vswhere.
rem   - Prebuilt dependencies: run "pwsh .\setup-deps.ps1" once from the repo root.
rem   - Optional: jom.exe on PATH or in JOM_DIR for parallel builds (falls back to nmake).
rem
rem Set DEBUG_MIC_AB_CAPTURE=1 to build with the debug mic A/B capture combo.

setlocal enabledelayedexpansion

set SCRIPT_DIR=%~dp0
set SOURCE_ROOT=%SCRIPT_DIR:~0,-1%
for %%i in ("%SOURCE_ROOT%\..") do set SOURCE_ROOT=%%~fi
echo Source root: %SOURCE_ROOT%

if not defined QT_DIR set QT_DIR=C:\Qt\6.12.1\msvc2022_64
set QT_PATH=%QT_DIR%\bin
if not exist "%QT_PATH%\qmake.exe" (
    echo qmake.exe not found in %QT_PATH%. Set QT_DIR to your Qt msvc2022_64 folder.
    exit /b 1
)
set PATH=%QT_PATH%;%PATH%
if defined JOM_DIR set PATH=%JOM_DIR%;%PATH%

if not exist "%SOURCE_ROOT%\libs\windows\lib\x64\avcodec.lib" (
    echo Prebuilt dependencies missing. Run: pwsh "%SOURCE_ROOT%\setup-deps.ps1"
    exit /b 1
)

set VSWHERE="%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set VS_PATH=
for /f "usebackq delims=" %%i in (`%VSWHERE% -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set VS_PATH=%%i
if not defined VS_PATH (
    echo Visual Studio with C++ tools not found.
    exit /b 1
)
call "%VS_PATH%\VC\Auxiliary\Build\vcvarsall.bat" x64 >nul
if errorlevel 1 (
    echo vcvarsall.bat failed
    exit /b 1
)
set VC_REDIST_DLL_PATH=
for /f "usebackq delims=" %%i in (`%VSWHERE% -latest -products * -find VC\Redist\MSVC\*\x64\Microsoft.VC*.CRT`) do set VC_REDIST_DLL_PATH=%%i

set /p VERSION=<"%SOURCE_ROOT%\app\version.txt"
set BUILD_DIR=%SOURCE_ROOT%\build\build-x64-release
set DEPLOY_DIR=%SOURCE_ROOT%\build\deploy-x64-release
set PACKAGE=%SOURCE_ROOT%\build\MoonlightMicPortable-x64-%VERSION%.zip
if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"
if exist "%DEPLOY_DIR%" rmdir /s /q "%DEPLOY_DIR%"
mkdir "%DEPLOY_DIR%"

set EXTRA_QMAKE_CONFIG=
if defined DEBUG_MIC_AB_CAPTURE set EXTRA_QMAKE_CONFIG=CONFIG+=debug-mic-ab-capture

echo.
echo qmake configure...
pushd "%BUILD_DIR%"
qmake "%SOURCE_ROOT%\moonlight-qt.pro" CONFIG+=release %EXTRA_QMAKE_CONFIG%
if errorlevel 1 (
    echo qmake failed
    popd
    exit /b 1
)

where /q jom.exe
if errorlevel 1 (
    echo jom.exe not found, using nmake
    set MAKE_CMD=nmake.exe
) else (
    set MAKE_CMD=jom.exe
)
echo Building with !MAKE_CMD!...
!MAKE_CMD! release
set RC=!errorlevel!
popd
if !RC! NEQ 0 (
    echo Build failed with code !RC!
    exit /b !RC!
)

echo.
echo Deploying...
copy /Y "%BUILD_DIR%\app\release\Moonlight.exe" "%DEPLOY_DIR%\" >nul || exit /b 1
"%QT_PATH%\windeployqt.exe" --dir "%DEPLOY_DIR%" --release --qmldir "%SOURCE_ROOT%\app\gui" --no-opengl-sw --no-compiler-runtime --no-sql --no-system-d3d-compiler --no-system-dxc-compiler --skip-plugin-types qmltooling,generic --no-ffmpeg --force-openssl --no-quickcontrols2fusion --no-quickcontrols2imagine --no-quickcontrols2universal --no-quickcontrols2fusionstyleimpl --no-quickcontrols2imaginestyleimpl --no-quickcontrols2universalstyleimpl --no-quickcontrols2windowsstyleimpl --no-quickcontrols2fluentwinui3styleimpl "%DEPLOY_DIR%\Moonlight.exe"
if errorlevel 1 (
    echo windeployqt failed
    exit /b 1
)
for %%d in (Fusion Imagine Universal Windows FluentWinUI3) do if exist "%DEPLOY_DIR%\qml\QtQuick\Controls\%%d" rmdir /s /q "%DEPLOY_DIR%\qml\QtQuick\Controls\%%d"
if exist "%DEPLOY_DIR%\qml\QtQuick\NativeStyle" rmdir /s /q "%DEPLOY_DIR%\qml\QtQuick\NativeStyle"
if exist "%DEPLOY_DIR%\icuuc.dll" del /f /q "%DEPLOY_DIR%\icuuc.dll"

copy /Y "%SOURCE_ROOT%\libs\windows\lib\x64\*.dll" "%DEPLOY_DIR%\" >nul || exit /b 1
copy /Y "%BUILD_DIR%\AntiHooking\release\AntiHooking.dll" "%DEPLOY_DIR%\" >nul || exit /b 1
copy /Y "%SOURCE_ROOT%\app\SDL_GameControllerDB\gamecontrollerdb.txt" "%DEPLOY_DIR%\" >nul || exit /b 1
if defined VC_REDIST_DLL_PATH copy /Y "%VC_REDIST_DLL_PATH%\*.dll" "%DEPLOY_DIR%\" >nul
rem Portable mode: settings are stored next to the executable.
echo. > "%DEPLOY_DIR%\portable.dat"

if exist "%PACKAGE%" del /f /q "%PACKAGE%"
powershell -NoProfile -Command "$ErrorActionPreference = 'Stop'; Add-Type -AssemblyName System.IO.Compression.FileSystem; [System.IO.Compression.ZipFile]::CreateFromDirectory($env:DEPLOY_DIR, $env:PACKAGE)" || exit /b 1
if not exist "%PACKAGE%" exit /b 1

echo.
echo BUILD SUCCESSFUL
echo Folder: %DEPLOY_DIR%
echo Zip:    %PACKAGE%
exit /b 0
