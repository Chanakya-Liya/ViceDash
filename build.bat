@echo off
rem Builds bin\Speedometer.asi with Visual Studio (double-click, or run it from a prompt).
rem Then copy bin\Speedometer.asi and Speedometer.ini into your mods folder, next to ViceHook.dll.
setlocal
cd /d "%~dp0"
echo %CMDCMDLINE% | findstr /I /C:"/c " >nul && set "PAUSE_AT_END=1"
rem The compiler: from an x64 Native Tools prompt, or found with vswhere.
where cl >nul 2>&1 && goto have_cl
set "VCVARS="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto no_vswhere
setlocal EnableDelayedExpansion
for /f "usebackq delims=" %%I in (`""!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath"`) do if exist "%%I\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%%I\VC\Auxiliary\Build\vcvars64.bat"
endlocal & set "VCVARS=%VCVARS%"
:no_vswhere
if not defined VCVARS (echo Visual Studio's C++ compiler was not found: install "Desktop development with C++", or run this from an x64 Native Tools prompt. & goto fail)
call "%VCVARS%" >nul
where cl >nul 2>&1 || (echo cl.exe is still not available. & goto fail)
:have_cl

if not exist build mkdir build
if not exist bin mkdir bin
lib /nologo /def:sdk\vicehook\ViceHook.def /machine:x64 /out:build\ViceHook.lib >nul
if errorlevel 1 goto fail
cl /nologo /std:c++17 /O2 /MT /LD /utf-8 /W3 /DWIN32_LEAN_AND_MEAN /Isdk\vicehook\inc /Isrc src\speedometer.cpp /Fobuild\ /Fe:bin\Speedometer.asi /link /NOLOGO build\ViceHook.lib user32.lib kernel32.lib
if errorlevel 1 goto fail
del bin\Speedometer.exp bin\Speedometer.lib 2>nul
echo Built bin\Speedometer.asi
goto done
:fail
echo Build stopped.
set "FAILED=1"
:done
if defined PAUSE_AT_END pause
if defined FAILED exit /b 1
exit /b 0
