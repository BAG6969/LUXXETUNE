@echo off
setlocal
rem ===== LUXXETUNE one-click build + installer =====
rem Requirements: Visual Studio 2022 (Desktop C++), CMake 3.22+, Git, Inno Setup 6 (optional, for the installer)

where cmake >nul 2>nul
if errorlevel 1 goto nocmake

cmake -S . -B build -G "Visual Studio 17 2022" -A x64
if errorlevel 1 goto fail
cmake --build build --config Release --parallel
if errorlevel 1 goto fail

set ISCC="%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe"
if not exist %ISCC% goto noinno
%ISCC% installer\LUXXETUNE.iss
if errorlevel 1 goto fail
echo.
echo SUCCESS: installer\Output\LUXXETUNE_Setup.exe
goto end

:noinno
echo.
echo Plugin built: build\LUXXETUNE_artefacts\Release\VST3\LUXXETUNE.vst3
echo Install Inno Setup 6 from https://jrsoftware.org/isinfo.php and run this script again to get the installer exe.
goto end

:nocmake
echo CMake not found. Install it from https://cmake.org/download/ and try again.
exit /b 1

:fail
echo Build failed.
exit /b 1

:end
endlocal
