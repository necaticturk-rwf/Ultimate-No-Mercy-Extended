@echo off
rem NMU Cutscene Lab - shared helper for the numbered .bat files. Not meant to be opened by itself.
rem
rem   call labtool.cmd findgame          sets NMUGAME (the folder with "Ultimate No Mercy.exe") and LAB
rem   call labtool.cmd install <lab>     copies stories\<lab>\nmu_*.json into the game's stories folder
rem   call labtool.cmd remove            deletes the lab's stories from the game's stories folder
rem
rem Safety rules (Phase 2):
rem   * Only files named nmu_*.json are ever written or deleted, and only inside the game's "stories" folder.
rem   * A file that is already there and is NOT a lab file (it lacks the text "NMU Cutscene Lab P2") is never
rem     replaced or deleted. A lab file from an older lab version is replaced by the new one.
rem   * Saves, settings and every other game file are never touched.
rem
rem No setlocal here on purpose: NMUGAME and LAB must reach the .bat that called this.
rem No parenthesised blocks with paths in them: a folder name with ")" in it (for example
rem "Program Files (x86)") would break them. Paths are always used in quotes.

for %%I in ("%~dp0..") do set "LAB=%%~fI"
set "NMU_MARK=NMU Cutscene Lab P2"
if "%~1"=="" goto :usage
goto :cmd_%~1

:usage
echo labtool.cmd: findgame / install ^<lab^> / remove
exit /b 2

rem ------------------------------------------------------------------------------------------------------------
:cmd_findgame
call :findgame
exit /b %errorlevel%

:findgame
set "NMUGAME="
set "NMU_SAVED=%LAB%\tools\game_folder.txt"
rem 1. the folder remembered from last time
if exist "%NMU_SAVED%" for /f "usebackq tokens=1* delims==" %%a in ("%NMU_SAVED%") do set "NMUGAME=%%b"
if defined NMUGAME if exist "%NMUGAME%\Ultimate No Mercy.exe" goto :found
set "NMUGAME="
rem 2. the lab unzipped into the game folder (or one folder deeper, as Windows' "Extract All" does)
for %%D in ("%LAB%\.." "%LAB%\..\.." "%LAB%") do if not defined NMUGAME if exist "%%~fD\Ultimate No Mercy.exe" set "NMUGAME=%%~fD"
if defined NMUGAME goto :found
rem 3. ask
echo.
echo  The lab could not find "Ultimate No Mercy.exe" next to its folder.
echo  (The easiest fix: unzip the lab into your Ultimate No Mercy folder.)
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
rem (remember it: "set" writes NAME=value safely whatever the folder's name holds)
set NMUGAME>"%NMU_SAVED%" 2>nul
exit /b 0

rem ------------------------------------------------------------------------------------------------------------
:cmd_install
call :findgame || exit /b 1
set "NMU_SRC=%LAB%\stories\%~2"
if not exist "%NMU_SRC%\nmu_*.json" echo  This package has no "%~2" stories (folder "stories\%~2" is missing).
if not exist "%NMU_SRC%\nmu_*.json" exit /b 1
if not exist "%NMUGAME%\stories\" mkdir "%NMUGAME%\stories"
if not exist "%NMUGAME%\stories\" echo  Could not make the game's "stories" folder.
if not exist "%NMUGAME%\stories\" exit /b 1
set /a NMU_NEW=0, NMU_UPD=0, NMU_SAME=0, NMU_KEPT=0, NMU_FAIL=0
for %%F in ("%NMU_SRC%\nmu_*.json") do call :install_one "%%~fF" "%%~nxF"
if not "%~3"=="quiet" echo.
if not "%~3"=="quiet" echo  Game folder: "%NMUGAME%"
if not "%~3"=="quiet" echo  Stories added: %NMU_NEW%   updated (older lab version): %NMU_UPD%   already there: %NMU_SAME%
if %NMU_KEPT% GTR 0 echo  Kept, NOT replaced (a story of yours with the same file name): %NMU_KEPT%
if %NMU_FAIL% GTR 0 echo  Could not copy: %NMU_FAIL%  (is the game folder read-only, or the game running?)
if %NMU_FAIL% GTR 0 exit /b 1
exit /b 0

:install_one
set "NMU_DST=%NMUGAME%\stories\%~2"
if not exist "%NMU_DST%" goto :install_new
fc /b "%~1" "%NMU_DST%" >nul 2>&1
if not errorlevel 1 set /a NMU_SAME+=1 & goto :eof
findstr /m /c:"%NMU_MARK%" "%NMU_DST%" >nul 2>&1
if errorlevel 1 goto :install_kept
copy /y "%~1" "%NMU_DST%" >nul 2>&1
if errorlevel 1 set /a NMU_FAIL+=1 & goto :eof
set /a NMU_UPD+=1
goto :eof
:install_kept
echo  KEPT: stories\%~2 is not a lab file - it was left exactly as it is.
set /a NMU_KEPT+=1
goto :eof
:install_new
copy "%~1" "%NMU_DST%" >nul 2>&1
if errorlevel 1 set /a NMU_FAIL+=1 & goto :eof
set /a NMU_NEW+=1
goto :eof

rem ------------------------------------------------------------------------------------------------------------
:cmd_remove
call :findgame || exit /b 1
set /a NMU_DEL=0, NMU_KEPT=0, NMU_FAIL=0
for %%F in ("%NMUGAME%\stories\nmu_*.json") do call :remove_one "%%~fF" "%%~nxF"
echo.
echo  Game folder: "%NMUGAME%"
echo  Lab stories removed: %NMU_DEL%
if %NMU_KEPT% GTR 0 echo  Kept (nmu_*.json files that are not lab files): %NMU_KEPT%
if %NMU_FAIL% GTR 0 echo  Could not delete: %NMU_FAIL%  (is the game running?)
if %NMU_FAIL% GTR 0 exit /b 1
exit /b 0

:remove_one
findstr /m /c:"%NMU_MARK%" "%~1" >nul 2>&1
if errorlevel 1 echo  KEPT: stories\%~2 is not a lab file.
if errorlevel 1 set /a NMU_KEPT+=1 & goto :eof
del /f /q "%~1" >nul 2>&1
if exist "%~1" set /a NMU_FAIL+=1 & goto :eof
set /a NMU_DEL+=1
goto :eof
