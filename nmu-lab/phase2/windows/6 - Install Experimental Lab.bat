@echo off
setlocal
title NMU Cutscene Lab - Install Experimental Lab (raw places 9-15, effects)
rem Copies this lab's test stories (nmu_*.json) into the game's "stories" folder.
rem Never replaces a story of yours, never touches saves or settings. "9 - Remove all lab stories.bat" undoes it.
for %%I in ("%~dp0.") do set "LAB=%%~fI"
echo.
echo  Installing the Experimental Lab (raw places 9-15, effects)...
call "%LAB%\tools\labtool.cmd" install experimental
if errorlevel 1 goto :end
echo.
echo  In the game: Story Mode - the stories named LAB X01 ... LAB X15.
echo  The list shows 8 stories a page, in file-name order.
echo  WARNING: these are experiments. Some of them (LAB X11, X12, X13) may crash the game.
echo  Nothing is saved by a story, so a crash costs nothing but a restart.
echo  Read "guides\EXPERIMENTAL LAB.txt" before you start.
:end
echo.
if not defined NMU_LAB_NO_PAUSE pause
endlocal
