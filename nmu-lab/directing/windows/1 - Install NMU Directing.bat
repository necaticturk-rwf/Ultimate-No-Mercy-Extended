@echo off
setlocal
title NMU Directing - install (milestone 4 revision 2)
rem Copies the NMU Directing add-on into the game's assets\mods folder and the two test stories into its stories folder.
rem Never replaces a story of yours, never touches saves or settings. "2 - Remove NMU Directing.bat" undoes it.
echo.
echo  Installing NMU Directing (milestone 4 revision 2)...
call "%~dp0files\nmu_directing_tool.cmd" install
if errorlevel 1 goto :end
echo.
echo  Next: start the game. In Story Mode pick "NMU M4R2 DIRECTING DEMO" (any wrestler).
echo  ("NMU M4 CROWD TEST" is unchanged: no need to play it again.)
echo  Read "READ ME.txt" for what to look for.
:end
echo.
if not defined NMU_NO_PAUSE pause
endlocal
