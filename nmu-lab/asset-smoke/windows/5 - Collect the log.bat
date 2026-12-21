@echo off
setlocal
title NMU Asset Smoke Test - collect the log
rem Copies the game's NoMercyRecompiled.log and the newest crash report into smoke_log\ (next to this file's folder). Reads only; nothing in the game is changed.
echo.
call "%~dp0files\nmu_smoke_tool.cmd" logs
echo.
if not defined NMU_NO_PAUSE pause
endlocal
