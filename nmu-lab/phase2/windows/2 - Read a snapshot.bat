@echo off
setlocal
title NMU Cutscene Lab - Read a snapshot
rem ------------------------------------------------------------------------------------------------------------
rem Makes a report from a memory snapshot. Use it:
rem   * by dragging a snapshot file (*.rdram.bin or *_rdram.bin) onto this .bat file, or
rem   * by double-clicking it: it then reads the newest snapshot in the lab's "snapshots" folder, or if there is
rem     none, the newest crash snapshot the game wrote itself (crash_reports folder, *_rdram.bin).
rem Reading never changes the snapshot. The report goes into the lab's "reports" folder.
rem ------------------------------------------------------------------------------------------------------------
for %%I in ("%~dp0.") do set "LAB=%%~fI"
set "EXTRACT=%LAB%\tools\nmu_extract.exe"
if not exist "%EXTRACT%" echo  "tools\nmu_extract.exe" is missing. Unzip the whole lab package again.
if not exist "%EXTRACT%" goto :end

set "PICK="
if not "%~1"=="" set "PICK=%~f1"
if defined PICK goto :have
rem the newest of the lab's own snapshots (their names hold the date and time, so the last name is the newest)
for %%F in ("%LAB%\snapshots\snapshot_*.rdram.bin") do set "PICK=%%~fF"
if defined PICK goto :have
rem the game's own crash and freeze snapshots
call "%LAB%\tools\labtool.cmd" findgame
if errorlevel 1 goto :end
for /f "delims=" %%F in ('dir /b /a-d /o-d "%NMUGAME%\crash_reports\*_rdram.bin" 2^>nul') do if not defined PICK set "PICK=%NMUGAME%\crash_reports\%%F"
if defined PICK goto :have
for /f "delims=" %%F in ('dir /b /a-d /o-d "%LOCALAPPDATA%\NoMercyRecompiled\crash_reports\*_rdram.bin" 2^>nul') do if not defined PICK set "PICK=%LOCALAPPDATA%\NoMercyRecompiled\crash_reports\%%F"
if defined PICK goto :have
echo.
echo  No snapshot found. Run "1 - Take a snapshot.bat" first,
echo  or drag a *.rdram.bin / *_rdram.bin file onto this .bat file.
goto :end

:have
if not exist "%PICK%" echo  No such file: "%PICK%"
if not exist "%PICK%" goto :end
for %%F in ("%PICK%") do set "NAME=%%~nF"
set "NAME=%NAME:.rdram=%"
set "NAME=%NAME:_rdram=%"
set "REPORT=%LAB%\reports\%NAME%"
echo.
echo  Reading "%PICK%"
"%EXTRACT%" "%PICK%" "%REPORT%"
if errorlevel 1 echo  The snapshot could not be read completely; see the report for what could be read.
echo.
echo  Report: "%REPORT%\report.txt"
echo  A crash or freeze snapshot shows the game's state at that moment: section 0 of the
echo  report says whether a scene's tables were in memory.
if not defined NMU_LAB_NO_NOTEPAD if exist "%REPORT%\report.txt" start "" notepad "%REPORT%\report.txt"

:end
echo.
if not defined NMU_LAB_NO_PAUSE pause
endlocal
