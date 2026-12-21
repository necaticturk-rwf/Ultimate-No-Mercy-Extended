@echo off
setlocal
title NMU Asset Smoke Test - OFF (stock Locker Room)
rem Mode OFF: the add-on only writes log lines; the room is exactly the stock one (control test).
rem Never replaces a story of yours, never touches saves, settings, the ROM or the Directing add-on. "6 - Remove the Smoke Test.bat" undoes it.
echo.
echo  Installing: OFF (stock Locker Room) ...
call "%~dp0files\nmu_smoke_tool.cmd" install off
if errorlevel 1 goto :end
echo.
echo  Next: start the game (close it first if it was running), Story Mode, play "NMU M523A S1 FIXED" and check the room is as always.
echo  Read "0 - READ ME FIRST.txt" for what to look at and which files to send back.
:end
echo.
if not defined NMU_NO_PAUSE pause
endlocal
