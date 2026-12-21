@echo off
rem NMU Asset Smoke Test (M5.2.3A) - shared helper for the numbered .bat files. Not meant to be opened by itself.
rem
rem   call nmu_smoke_tool.cmd install NAME   NAME: off single_std single_nolook single_rgb200 full_std full_nolook full_rgb200
rem                                          copies files\NAME.nrm into the game's assets\mods folder as nmu_asset_smoke.nrm (the
rem                                          one add-on file; an older copy of it, here or in the game's own mods folders, is
rem                                          deleted first so the game takes the new one) and the three test stories into stories
rem   call nmu_smoke_tool.cmd remove         deletes nmu_asset_smoke.nrm (every copy) and the three test stories
rem   call nmu_smoke_tool.cmd logs           copies the game's log and the newest crash report into smoke_log\ and writes
rem                                          smoke_log\smoke_events.txt (the add-on's own lines)
rem
rem Safety rules:
rem   * Writes or deletes only nmu_asset_smoke.nrm (in the game's assets\mods folder and the game's own mods folders) and
rem     nmu_m523a_s1_fixed_views.json / nmu_m523a_s2_sweeps.json / nmu_m523a_s3_scale.json (in the game's stories folder).
rem   * A story file of those names that is not this package's (it lacks the text "NMU Directing M5.2.3A") is never replaced or deleted.
rem   * Saves, settings, mods.json, the game's program, the ROM, the Directing add-on and every other game file are never touched.
rem No parenthesised blocks with paths in them: a folder name with ")" would break them. Paths always in quotes.

for %%I in ("%~dp0..") do set "PKG=%%~fI"
set "NMU_MARK=NMU Directing M5.2.3A"
set "NMU_NRM=nmu_asset_smoke.nrm"
set "NMU_S1=nmu_m523a_s1_fixed_views.json"
set "NMU_S2=nmu_m523a_s2_sweeps.json"
set "NMU_S3=nmu_m523a_s3_scale.json"
if "%~1"=="" exit /b 2
goto :cmd_%~1

:findgame
set "NMUGAME="
for %%D in ("%PKG%\.." "%PKG%\..\.." "%PKG%") do if not defined NMUGAME if exist "%%~fD\Ultimate No Mercy.exe" set "NMUGAME=%%~fD"
if defined NMUGAME goto :found
echo.
echo  Could not find "Ultimate No Mercy.exe" next to this folder.
echo  (The easiest fix: unzip this package into your Ultimate No Mercy folder.)
echo.
:ask
echo  Drag "Ultimate No Mercy.exe" from your game folder into this window, then press Enter.
echo  (Or just press Enter to stop.)
set "NMU_ANSWER="
set /p "NMU_ANSWER=> "
if not defined NMU_ANSWER exit /b 1
set "NMU_ANSWER=%NMU_ANSWER:"=%"
if exist "%NMU_ANSWER%\Ultimate No Mercy.exe" for %%D in ("%NMU_ANSWER%") do set "NMUGAME=%%~fD"
if not defined NMUGAME for %%F in ("%NMU_ANSWER%") do if exist "%%~dpFUltimate No Mercy.exe" set "NMUGAME=%%~dpF"
if not defined NMUGAME echo  That is not the folder of "Ultimate No Mercy.exe". Try again.
if not defined NMUGAME goto :ask
if "%NMUGAME:~-1%"=="\" set "NMUGAME=%NMUGAME:~0,-1%"
:found
exit /b 0

:cmd_install
if "%~2"=="" echo  install needs a name (off, single_std, ...)
if "%~2"=="" exit /b 2
call :findgame || exit /b 1
if not exist "%PKG%\files\%~2.nrm" echo  This package is incomplete or the name is wrong: files\%~2.nrm is missing.
if not exist "%PKG%\files\%~2.nrm" exit /b 1
set /a NMU_GONE=0
call :delete "%NMUGAME%\mods\%NMU_NRM%"
if defined LOCALAPPDATA call :delete "%LOCALAPPDATA%\NoMercyRecompiled\mods\%NMU_NRM%"
if not exist "%NMUGAME%\assets\mods\" mkdir "%NMUGAME%\assets\mods"
copy /y "%PKG%\files\%~2.nrm" "%NMUGAME%\assets\mods\%NMU_NRM%" >nul
if errorlevel 1 echo  Could not copy the add-on (is the game running, or the folder read-only?)
if errorlevel 1 exit /b 1
if not exist "%NMUGAME%\stories\" mkdir "%NMUGAME%\stories"
call :put_story "%NMU_S1%" || exit /b 1
call :put_story "%NMU_S2%" || exit /b 1
call :put_story "%NMU_S3%" || exit /b 1
> "%PKG%\installed_mode.txt" echo %~2
echo  Game folder: "%NMUGAME%"
echo  Installed:   %~2   (assets\mods\%NMU_NRM%; the game copies it into its mods folder when it starts)
echo  Stories:     stories\%NMU_S1%, stories\%NMU_S2%, stories\%NMU_S3%
if not exist "%NMUGAME%\assets\mods\nmu_directing.nrm" echo  NOTE: the Directing add-on 0.7.0 (nmu_directing.nrm) is not in assets\mods: the stories would then play
if not exist "%NMUGAME%\assets\mods\nmu_directing.nrm" echo        without their fixed cameras and positions. Install it first (the NMU Directing package).
exit /b 0

:cmd_remove
call :findgame || exit /b 1
set /a NMU_GONE=0
call :delete "%NMUGAME%\assets\mods\%NMU_NRM%"
call :delete "%NMUGAME%\mods\%NMU_NRM%"
if defined LOCALAPPDATA call :delete "%LOCALAPPDATA%\NoMercyRecompiled\mods\%NMU_NRM%"
call :drop_story "%NMU_S1%"
call :drop_story "%NMU_S2%"
call :drop_story "%NMU_S3%"
if exist "%PKG%\installed_mode.txt" del /f /q "%PKG%\installed_mode.txt" >nul 2>&1
echo  Game folder: "%NMUGAME%"
echo  Files removed: %NMU_GONE%
exit /b 0

:cmd_logs
call :findgame || exit /b 1
set "NMU_LOGDIR=%PKG%\smoke_log"
if not exist "%NMU_LOGDIR%\" mkdir "%NMU_LOGDIR%"
set "NMU_LOG="
if exist "%NMUGAME%\NoMercyRecompiled.log" set "NMU_LOG=%NMUGAME%\NoMercyRecompiled.log"
if not defined NMU_LOG if defined LOCALAPPDATA if exist "%LOCALAPPDATA%\NoMercyRecompiled\NoMercyRecompiled.log" set "NMU_LOG=%LOCALAPPDATA%\NoMercyRecompiled\NoMercyRecompiled.log"
if not defined NMU_LOG echo  No NoMercyRecompiled.log found (game folder or %%LOCALAPPDATA%%\NoMercyRecompiled). Play a test first, then run this again.
if not defined NMU_LOG exit /b 1
copy /y "%NMU_LOG%" "%NMU_LOGDIR%\NoMercyRecompiled.log" >nul
findstr /r /c:"second: 52[0-9][0-9][0-9] KB in use" "%NMU_LOG%" > "%NMU_LOGDIR%\smoke_events.txt"
if exist "%PKG%\installed_mode.txt" copy /y "%PKG%\installed_mode.txt" "%NMU_LOGDIR%\installed_mode.txt" >nul
set "NMU_CRASH="
if exist "%NMUGAME%\crash_reports\" for /f "delims=" %%F in ('dir /b /o-d "%NMUGAME%\crash_reports\crash_*.txt" 2^>nul') do if not defined NMU_CRASH set "NMU_CRASH=%%F"
if defined NMU_CRASH copy /y "%NMUGAME%\crash_reports\%NMU_CRASH%" "%NMU_LOGDIR%\%NMU_CRASH%" >nul
echo  Log copied from: "%NMU_LOG%"
echo  Folder to send:  "%NMU_LOGDIR%"
echo    NoMercyRecompiled.log, smoke_events.txt (the add-on's lines)
if defined NMU_CRASH echo    %NMU_CRASH% (the newest crash report)
if not defined NMU_CRASH echo    (no crash report found)
exit /b 0

:put_story
set "NMU_DST=%NMUGAME%\stories\%~1"
if not exist "%NMU_DST%" goto :copy_story
findstr /c:"%NMU_MARK%" "%NMU_DST%" >nul 2>&1
if errorlevel 1 echo  Kept, NOT replaced: "%NMU_DST%" is a story of yours with the same name.
if errorlevel 1 exit /b 0
:copy_story
copy /y "%PKG%\files\%~1" "%NMU_DST%" >nul
if errorlevel 1 echo  Could not copy the story %~1.
if errorlevel 1 exit /b 1
exit /b 0

:drop_story
set "NMU_DST=%NMUGAME%\stories\%~1"
if not exist "%NMU_DST%" exit /b 0
findstr /c:"%NMU_MARK%" "%NMU_DST%" >nul 2>&1
if errorlevel 1 echo  Kept: "%NMU_DST%" is not this package's story.
if errorlevel 1 exit /b 0
call :delete "%NMU_DST%"
exit /b 0

:delete
if not exist "%~1" exit /b 0
del /f /q "%~1" >nul 2>&1
if exist "%~1" echo  Could not delete "%~1" (is the game running?)
if not exist "%~1" set /a NMU_GONE+=1
exit /b 0
