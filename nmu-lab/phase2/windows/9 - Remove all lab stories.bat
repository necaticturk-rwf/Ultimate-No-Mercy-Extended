@echo off
setlocal
title NMU Cutscene Lab - Remove all lab stories
rem Deletes the lab's test stories from the game's "stories" folder: only files named nmu_*.json that contain the
rem text "NMU Cutscene Lab P2". Your own stories, saves and settings are never touched. The lab folder itself
rem (with your reports) stays: delete it by hand when you no longer need it.
for %%I in ("%~dp0.") do set "LAB=%%~fI"
if defined NMU_LAB_YES goto :go
echo.
echo  This removes every NMU Cutscene Lab story from the game's Story Mode list.
echo  Your own stories, saves and settings are not touched. Reports are kept.
choice /c YN /m "  Remove the lab stories now"
if errorlevel 2 goto :end
:go
call "%LAB%\tools\labtool.cmd" remove
:end
echo.
if not defined NMU_LAB_NO_PAUSE pause
endlocal
