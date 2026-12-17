@echo off
setlocal
title NMU Directing - install (milestone 3.1)
rem Copies the NMU Directing add-on into the game's assets\mods folder and the demo story into its stories folder.
rem Never replaces a story of yours, never touches saves or settings. "2 - Remove NMU Directing.bat" undoes it.
echo.
echo  Installing NMU Directing (milestone 3.1)...
call "%~dp0files\nmu_directing_tool.cmd" install
if errorlevel 1 goto :end
echo.
echo  Next: start the game. In Story Mode pick "NMU M3.1 DIRECTING DEMO" (any wrestler).
echo  Read "READ ME.txt" for what to look for.
:end
echo.
if not defined NMU_NO_PAUSE pause
endlocal
