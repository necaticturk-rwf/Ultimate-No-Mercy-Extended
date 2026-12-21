@echo off
rem NMU Backstage Asset Extraction Toolkit - shared helper. Not meant to be opened by itself.
rem   call bse.cmd "<room>[,<room>]" (quoted: a comma splits arguments in cmd.exe)  <rooms> [file to drop: a ROM (.z64 .n64 .v64 .zip) or a RAM snapshot (.bin)]
rem Reads only. Writes only into "NMU_Backstage_Reference_Assets" next to the toolkit. Never touches the game, the saves or the ROM.
setlocal
for %%I in ("%~dp0..") do set "TK=%%~fI"
set "ROOMS=%~1"
set "DROP=%~2"
set "PY="
rem The release ZIP carries its own Python in "runtime\" (no install needed); a source checkout falls back to the system's Python 3.8+.
if exist "%TK%\runtime\python.exe" set PY="%TK%\runtime\python.exe"
if defined PY goto :havepy
py -3 -c "import sys;sys.exit(0 if sys.version_info>=(3,8) else 1)" >nul 2>&1
if not errorlevel 1 set "PY=py -3"
if not defined PY python -c "import sys;sys.exit(0 if sys.version_info>=(3,8) else 1)" >nul 2>&1
if not defined PY if not errorlevel 1 set "PY=python"
if not defined PY goto :nopython
:havepy
set "ROMARG="
set "SNAPARG="
rem (the extension comes from "for %%~x": a %VAR:~-4% on an unset variable expands to garbage in a batch file)
set "DROPEXT="
if defined DROP for %%F in ("%DROP%") do set "DROPEXT=%%~xF"
if /i "%DROPEXT%"==".bin" set SNAPARG=--snapshot "%DROP%"
if defined DROP if /i not "%DROPEXT%"==".bin" set ROMARG=--rom "%DROP%"

set "OUT=%TK%\NMU_Backstage_Reference_Assets"
echo.
echo  NMU Backstage Asset Extraction - rooms: %ROOMS%
echo  Output folder: "%OUT%"
echo  (Nothing is changed in the game, the ROM or your saves.)
echo.
if defined ROMARG goto :run
rem No ROM given: it is searched by its fingerprint in these folders (any file name, .z64 .n64 .v64 or .zip).
set ROMDIRS=--roms-dir "%TK%\roms" --roms-dir "%TK%\.." --roms-dir "%TK%\..\roms" --roms-dir "%TK%\..\..\roms"
:run
%PY% -I "%TK%\tools\run_extract.py" %ROMARG% %SNAPARG% %ROMDIRS% --out "%OUT%" --rooms "%ROOMS%" --names "%OUT%\names_all.json" %NMU_BSE_EXTRA%
set "RC=%errorlevel%"
echo.
if "%RC%"=="0" goto :ok
echo  The extraction did not finish (code %RC%). The lines above say why. "%OUT%\run_log.txt" has the same text.
echo  Send back run_log.txt (and asset_manifest.json) -- NOT the game files.
goto :end
:ok
echo  Done.
echo  Look first at  previews\asset_sheet.png  and  previews\perspective.png  in the room's folder.
if not defined NMU_BSE_NO_EXPLORER start "" explorer "%OUT%"
goto :end
:nopython
echo.
echo  Python was not found. The release ZIP carries its own in the "runtime" folder - was it unzipped completely?
echo  (A source checkout needs Python 3.8 or newer, plain Python, no extra packages.)
echo  Install it once: https://www.python.org/downloads/  (tick "Add python.exe to PATH"),
echo  or in a terminal:  winget install Python.Python.3.12
echo  then double-click this file again.
:end
echo.
if not defined NMU_BSE_NO_PAUSE pause
endlocal
