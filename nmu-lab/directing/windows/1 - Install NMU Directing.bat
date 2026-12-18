@echo off
setlocal
title NMU Directing - install (milestone 4.5 revision 1, diagnostic build)
rem Copies the NMU Directing add-on into the game's assets\mods folder and the test stories into its stories folder.
rem Never replaces a story of yours, never touches saves or settings. "2 - Remove NMU Directing.bat" undoes it.
echo.
echo  Installing NMU Directing (milestone 4.5 revision 1, diagnostic build)...
call "%~dp0files\nmu_directing_tool.cmd" install
if errorlevel 1 goto :end
echo.
echo  Next: start the game. In Story Mode play, in this order, and STOP at the first one that fails:
echo    0 "NMU M4R2 DIRECTING DEMO"   1 "NMU M45R1 T1 FOUR NATIVE"   2 "NMU M45R1 T2 EXTRA CHECK"
echo    3 "NMU M45R1 T3 HIDDEN"       4 "NMU M45R1 T4 TWO MEN"       5 "NMU M45R1 T5 FIVE STATIC"
echo  Read "READ ME.txt" for what to look for and which files to send.
:end
echo.
if not defined NMU_NO_PAUSE pause
endlocal
