@echo off
rem Runs the given command inside the VS 2022 x64 developer environment.
rem Usage: scripts\msvc.cmd <command...>
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo msvc.cmd: vswhere.exe not found at "%VSWHERE%". Install Visual Studio 2022 with the C++ workload. 1>&2
    exit /b 1
)
set "VSPATH="
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSPATH=%%i"
if not defined VSPATH (
    echo msvc.cmd: no Visual Studio installation found. 1>&2
    exit /b 1
)
if not exist "%VSPATH%\VC\Auxiliary\Build\vcvars64.bat" (
    echo msvc.cmd: vcvars64.bat missing; install the "Desktop development with C++" workload. 1>&2
    exit /b 1
)
rem vcvars itself looks for vswhere on PATH and prints a harmless error otherwise
set "PATH=%PATH%;%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
call "%VSPATH%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b %ERRORLEVEL%
%*
exit /b %ERRORLEVEL%
