@echo off
rem Builds a debug Hearthvale APK (portrait): scripts\build_apk.cmd [android-arm64 ^| android-x64]
rem   android-arm64 for phones (default), android-x64 for the emulator. Writes build\<preset>\apk\hearthvale.apk.
rem Needs the Android toolchain listed in bm-engine AGENTS.md (Android section).
setlocal
set PRESET=%~1
if "%PRESET%"=="" set PRESET=android-arm64
if not defined BM_ENGINE_DIR set BM_ENGINE_DIR=%~dp0..\..\bm-engine
call "%BM_ENGINE_DIR%\scripts\build_apk.cmd" %PRESET% hearthvale com.brewmonster.hearthvale Hearthvale sensorPortrait
