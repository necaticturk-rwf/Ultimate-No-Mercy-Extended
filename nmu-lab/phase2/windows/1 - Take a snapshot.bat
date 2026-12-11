@echo off
setlocal
title NMU Cutscene Lab - Take a snapshot
rem ------------------------------------------------------------------------------------------------------------
rem Starts Ultimate No Mercy with the game's own test switches, so that it saves its memory and closes by itself
rem after a few minutes. While you wait inside the lab's snapshot scene, the memory holds the scene's tables
rem (animations, camera moves, marks, stage list, victory scenes). The report is then made from that memory.
rem
rem   WCW_QUIT_AFTER=<seconds>   the game closes itself that long after its first frame (main.cpp)
rem   WCW_QA_STATE=<file.csv>    where it writes its state, and its memory as <file>.rdram.bin (crash_report.cpp)
rem
rem Both are only set for this one start of the game: a normal start of the game is not changed in any way.
rem Optional: "1 - Take a snapshot.bat" <seconds>   (no questions; used by the lab's automatic test)
rem ------------------------------------------------------------------------------------------------------------
for %%I in ("%~dp0.") do set "LAB=%%~fI"
set "EXTRACT=%LAB%\tools\nmu_extract.exe"
if not exist "%EXTRACT%" echo  "tools\nmu_extract.exe" is missing. Unzip the whole lab package again.
if not exist "%EXTRACT%" goto :end

echo.
echo  ============================================================================
echo   NMU Cutscene Lab - RAM snapshot (tests T-ANI-01, T-ANI-01b, T-CAM-01,
echo                                    T-LOC-01, T-VIC-01)
echo  ============================================================================
call "%LAB%\tools\labtool.cmd" findgame
if errorlevel 1 goto :end
call "%LAB%\tools\labtool.cmd" install snapshot quiet
if errorlevel 1 goto :end
echo.
echo  Game folder: "%NMUGAME%"
echo  The lab's snapshot story is in the game's Story Mode list as "LAB 00 SNAPSHOT".

set "SECS=%~1"
if defined SECS goto :have_secs
echo.
echo  What to do once the game is running:
echo    1. Main menu - Story Mode - choose "LAB 00 SNAPSHOT".
echo    2. At the Superstar select pick KANE (any Superstar works).
echo    3. The scene starts in the ring with the bubble "LAB 00 SNAPSHOT SCENE".
echo       Do NOT press anything now - just wait. (Pressed A by mistake? No problem:
echo       the next bubbles keep the scene on screen.)
echo    4. The game saves its memory and CLOSES BY ITSELF when the time is up.
echo       Do not close the game yourself: a game closed by hand saves nothing.
echo.
echo  How many minutes do you need to reach the "WAIT HERE" bubble?
echo    3 = 3 minutes (you know the menus well)
echo    5 = 5 minutes (recommended for the first time)
echo    8 = 8 minutes (the game starts slowly on this PC)
choice /c 358 /n /m "  Press 3, 5 or 8: "
if errorlevel 3 set "SECS=480" & goto :have_secs
if errorlevel 2 set "SECS=300" & goto :have_secs
set "SECS=180"
:have_secs

if not exist "%LAB%\snapshots\" mkdir "%LAB%\snapshots"
"%EXTRACT%" --timestamp >"%LAB%\snapshots\timestamp.tmp"
set "TS="
set /p TS=<"%LAB%\snapshots\timestamp.tmp"
del "%LAB%\snapshots\timestamp.tmp" >nul 2>&1
if not defined TS set "TS=latest"
set "WCW_QA_STATE=%LAB%\snapshots\snapshot_%TS%.csv"
set "WCW_QUIT_AFTER=%SECS%"
set "DUMP=%LAB%\snapshots\snapshot_%TS%.rdram.bin"
set "REPORT=%LAB%\reports\snapshot_%TS%"

echo.
echo  Starting the game. It will close by itself %SECS% seconds after its first frame.
echo  (This window waits for the game. Do not close this window.)
pushd "%NMUGAME%"
start "" /wait "%NMUGAME%\Ultimate No Mercy.exe"
popd
set "WCW_QA_STATE="
set "WCW_QUIT_AFTER="

if not exist "%DUMP%" goto :nodump
echo.
echo  The game saved its memory: "%DUMP%"
echo  Reading it...
"%EXTRACT%" "%DUMP%" "%REPORT%"
if errorlevel 1 goto :badread
echo.
echo  Done. The report is in "%REPORT%"
echo  Open report.txt first: section 0 says whether the scene's tables were in memory.
echo  Send back the whole "reports" folder (zipped). Do NOT send the .rdram.bin file
echo  (it is a 56 MB copy of the game's memory - you can delete the "snapshots" folder).
if not defined NMU_LAB_NO_NOTEPAD start "" notepad "%REPORT%\report.txt"
goto :end

:nodump
echo.
echo  The game closed, but no memory snapshot was written.
echo  Most likely the game was closed by hand, or it crashed, before the time was up.
echo  * Run this again and let the game close by itself (choose 8 minutes if you need more time).
echo  * If the game crashed: run "2 - Read a snapshot.bat" - it can read the game's own
echo    crash snapshot (crash_reports folder) instead.
echo  * If this keeps happening, the lab folder's path may contain characters the game cannot
echo    use. Move the game folder to a simple path such as C:\Games\UltimateNoMercy and retry.
goto :end

:badread
echo.
echo  The snapshot could not be read completely. Whatever could be read is in "%REPORT%".

:end
echo.
if not defined NMU_LAB_NO_PAUSE pause
endlocal
