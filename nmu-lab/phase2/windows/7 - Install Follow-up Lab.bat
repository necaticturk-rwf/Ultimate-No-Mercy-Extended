@echo off
setlocal
title NMU Cutscene Lab - Install Follow-up Lab (after snapshot 1)
rem Copies this lab's test stories (nmu_*.json) into the game's "stories" folder.
rem Never replaces a story of yours, never touches saves or settings. "9 - Remove all lab stories.bat" undoes it.
for %%I in ("%~dp0.") do set "LAB=%%~fI"
echo.
echo  Installing the Follow-up Lab (after snapshot 1)...
call "%LAB%\tools\labtool.cmd" install followup
if errorlevel 1 goto :end
echo.
echo  In the game: Story Mode - the stories named LAB F01 ... LAB F10.
echo  The list shows 8 stories a page, in file-name order.
echo  Tip: run "9 - Remove all lab stories.bat" first if older lab stories are still installed,
echo  so the Story Mode list holds only these ten.
echo  Read "guides\FOLLOW-UP LAB.txt" before you start.
:end
echo.
if not defined NMU_LAB_NO_PAUSE pause
endlocal
