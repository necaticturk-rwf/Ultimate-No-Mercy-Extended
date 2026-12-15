@echo off
setlocal
title NMU Cutscene Lab - Install Animation Lab
rem Copies this lab's test stories (nmu_*.json) into the game's "stories" folder.
rem Never replaces a story of yours, never touches saves or settings. "9 - Remove all lab stories.bat" undoes it.
for %%I in ("%~dp0.") do set "LAB=%%~fI"
echo.
echo  Installing the Animation Lab...
call "%LAB%\tools\labtool.cmd" install animation
if errorlevel 1 goto :end
echo.
echo  In the game: Story Mode - the stories named LAB A01 ... LAB A39.
echo  The list shows 8 stories a page, in file-name order.
echo  Read "guides\ANIMATION LAB.txt" before you start.
:end
echo.
if not defined NMU_LAB_NO_PAUSE pause
endlocal
