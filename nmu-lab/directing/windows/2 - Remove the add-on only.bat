@echo off
setlocal
title NMU Directing - remove the add-on only
rem Deletes the NMU Directing add-on (from assets\mods and from the game's own mods folder). The demo stories stay:
rem without the add-on they play their fallback (the game's own marks and shots), for comparison.
echo.
echo  Removing the NMU Directing add-on (the demo stories stay)...
call "%~dp0files\nmu_directing_tool.cmd" remove addon
echo.
echo  The demo stories now play with the game's own marks and shots. "1 - Install NMU Directing.bat" brings the add-on back.
echo.
if not defined NMU_NO_PAUSE pause
endlocal
