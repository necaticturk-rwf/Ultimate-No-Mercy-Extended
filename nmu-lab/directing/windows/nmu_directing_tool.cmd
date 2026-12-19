@echo off
rem NMU Directing (milestone 4.5 revision 3) - shared helper for the numbered .bat files. Not meant to
rem be opened by itself.
rem
rem   call nmu_directing_tool.cmd install     copies files\nmu_directing.nrm into the game's assets\mods folder and the
rem                                          test stories (M4R2 demo, crowd test, tests 1-5, DX demo) into the game's stories
rem                                          folder; deletes the on-hold M4.5 demos A, B, C if this package's
rem   call nmu_directing_tool.cmd remove all  deletes them again (and the copy the game made in its mods folder)
rem   call nmu_directing_tool.cmd remove addon  deletes the add-on only: the stories stay and play their fallback
rem   call nmu_directing_tool.cmd rollback    puts back the M4R2 add-on (files\rollback_m4r2\nmu_directing.nrm, the
rem                                          approved 0.5.0 file) and deletes tests 1-5, the DX demo, the M4.6 test and the M4.5 demos; the M4R2
rem                                          demo and the crowd test stay
rem
rem Safety rules:
rem   * Writes or deletes only nmu_directing.nrm (in the game's assets\mods folder and in the game's own mods folders)
rem     and nmu_m1_directing_demo.json / nmu_m4_crowd_test.json / nmu_m45r1_t1_four_native.json /
rem     nmu_m45r1_t2_extra_check.json / nmu_m45r1_t3_extra_hidden.json / nmu_m45r1_t4_one_plus_extra.json /
rem     nmu_m45r1_t5_five_static.json / nmu_m45_dx_ambush_dynamic.json / nmu_m46_title_captions.json /
rem     nmu_m45_a_visibility.json / nmu_m45_b_directing.json /
rem     nmu_m45_c_dx_ambush.json (in the game's stories folder).
rem   * A story file of those names that is not this package's (it lacks the text "NMU Directing M", which every demo of this package has) is never replaced
rem     or deleted.
rem   * Saves, settings, mods.json and every other game file are never touched.
rem No parenthesised blocks with paths in them: a folder name with ")" would break them. Paths always in quotes.

for %%I in ("%~dp0..") do set "PKG=%%~fI"
set "NMU_MARK=NMU Directing M"
set "NMU_NRM=nmu_directing.nrm"
set "NMU_DEMO=nmu_m1_directing_demo.json"
set "NMU_TEST=nmu_m4_crowd_test.json"
set "NMU_M45A=nmu_m45_a_visibility.json"
set "NMU_M45B=nmu_m45_b_directing.json"
set "NMU_M45C=nmu_m45_c_dx_ambush.json"
set "NMU_T1=nmu_m45r1_t1_four_native.json"
set "NMU_T2=nmu_m45r1_t2_extra_check.json"
set "NMU_T3=nmu_m45r1_t3_extra_hidden.json"
set "NMU_T4=nmu_m45r1_t4_one_plus_extra.json"
set "NMU_T5=nmu_m45r1_t5_five_static.json"
set "NMU_T6=nmu_m45_dx_ambush_dynamic.json"
set "NMU_T7=nmu_m46_title_captions.json"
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
call :findgame || exit /b 1
if not exist "%PKG%\files\%NMU_NRM%" echo  This package is incomplete: files\%NMU_NRM% is missing.
if not exist "%PKG%\files\%NMU_NRM%" exit /b 1
if not exist "%NMUGAME%\assets\mods\" mkdir "%NMUGAME%\assets\mods"
copy /y "%PKG%\files\%NMU_NRM%" "%NMUGAME%\assets\mods\%NMU_NRM%" >nul
if errorlevel 1 echo  Could not copy the add-on (is the game running, or the folder read-only?)
if errorlevel 1 exit /b 1
if not exist "%NMUGAME%\stories\" mkdir "%NMUGAME%\stories"
call :put_story "%NMU_DEMO%" || exit /b 1
call :put_story "%NMU_TEST%" || exit /b 1
call :put_story "%NMU_T1%" || exit /b 1
call :put_story "%NMU_T2%" || exit /b 1
call :put_story "%NMU_T3%" || exit /b 1
call :put_story "%NMU_T4%" || exit /b 1
call :put_story "%NMU_T5%" || exit /b 1
call :put_story "%NMU_T6%" || exit /b 1
call :put_story "%NMU_T7%" || exit /b 1
set /a NMU_GONE=0
call :drop_story "%NMU_M45A%"
call :drop_story "%NMU_M45B%"
call :drop_story "%NMU_M45C%"
echo  Game folder: "%NMUGAME%"
echo  Add-on:      assets\mods\%NMU_NRM%  (the game copies it into its mods folder when it starts)
echo  Stories:     stories\%NMU_DEMO%, stories\%NMU_TEST%,
echo               stories\%NMU_T1%, stories\%NMU_T2%, stories\%NMU_T3%,
echo               stories\%NMU_T4%, stories\%NMU_T5%, stories\%NMU_T6%,
echo               stories\%NMU_T7%
echo  (The M4.5 demos A, B and C are on hold: not installed, removed if they were there.)
exit /b 0

:cmd_rollback
call :findgame || exit /b 1
if not exist "%PKG%\files\rollback_m4r2\%NMU_NRM%" echo  This package is incomplete: files\rollback_m4r2\%NMU_NRM% is missing.
if not exist "%PKG%\files\rollback_m4r2\%NMU_NRM%" exit /b 1
set /a NMU_GONE=0
call :delete "%NMUGAME%\mods\%NMU_NRM%"
if defined LOCALAPPDATA call :delete "%LOCALAPPDATA%\NoMercyRecompiled\mods\%NMU_NRM%"
if not exist "%NMUGAME%\assets\mods\" mkdir "%NMUGAME%\assets\mods"
copy /y "%PKG%\files\rollback_m4r2\%NMU_NRM%" "%NMUGAME%\assets\mods\%NMU_NRM%" >nul
if errorlevel 1 echo  Could not copy the M4R2 add-on (is the game running, or the folder read-only?)
if errorlevel 1 exit /b 1
call :drop_story "%NMU_T1%"
call :drop_story "%NMU_T2%"
call :drop_story "%NMU_T3%"
call :drop_story "%NMU_T4%"
call :drop_story "%NMU_T5%"
call :drop_story "%NMU_T6%"
call :drop_story "%NMU_T7%"
call :drop_story "%NMU_M45A%"
call :drop_story "%NMU_M45B%"
call :drop_story "%NMU_M45C%"
if not exist "%NMUGAME%\stories\" mkdir "%NMUGAME%\stories"
call :put_story "%NMU_DEMO%" || exit /b 1
call :put_story "%NMU_TEST%" || exit /b 1
echo  Game folder: "%NMUGAME%"
echo  Add-on:      assets\mods\%NMU_NRM% is the M4R2 add-on (0.5.0) again
echo  Stories:     stories\%NMU_DEMO% and stories\%NMU_TEST% kept; the M4.5 tests removed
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

:cmd_remove
call :findgame || exit /b 1
set /a NMU_GONE=0
call :delete "%NMUGAME%\assets\mods\%NMU_NRM%"
call :delete "%NMUGAME%\mods\%NMU_NRM%"
if defined LOCALAPPDATA call :delete "%LOCALAPPDATA%\NoMercyRecompiled\mods\%NMU_NRM%"
if not "%~2"=="all" goto :removed
call :drop_story "%NMU_DEMO%"
call :drop_story "%NMU_TEST%"
call :drop_story "%NMU_T1%"
call :drop_story "%NMU_T2%"
call :drop_story "%NMU_T3%"
call :drop_story "%NMU_T4%"
call :drop_story "%NMU_T5%"
call :drop_story "%NMU_T6%"
call :drop_story "%NMU_T7%"
call :drop_story "%NMU_M45A%"
call :drop_story "%NMU_M45B%"
call :drop_story "%NMU_M45C%"
:removed
echo  Game folder: "%NMUGAME%"
echo  Files removed: %NMU_GONE%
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
