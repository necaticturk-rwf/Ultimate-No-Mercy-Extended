@echo off
setlocal
title NMU Asset Smoke Test - SINGLE (left pedestal)
rem Mode SINGLE: one part, desk_left_pedestal, with its texture and palette.
rem Never replaces a story of yours, never touches saves, settings, the ROM or the Directing add-on. "6 - Remove the Smoke Test.bat" undoes it.
echo.
echo  Installing: SINGLE (left pedestal) ...
call "%~dp0files\nmu_smoke_tool.cmd" install single_std
if errorlevel 1 goto :end
echo.
echo  Next: start the game (close it first if it was running), Story Mode, play S1, S2, S3 (S1 first).
echo  Read "0 - READ ME FIRST.txt" for what to look at and which files to send back.
:end
echo.
if not defined NMU_NO_PAUSE pause
endlocal
