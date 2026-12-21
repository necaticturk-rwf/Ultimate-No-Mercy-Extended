@echo off
setlocal
title NMU Asset Smoke Test - install a variant
rem Variants are for the SECOND test, only after the first result: each changes ONE setting of the converter's defaults.
echo.
echo  Variants (each changes one thing; the default is "1 - ..." 2 / 3 above):
echo    1  SINGLE, WM_LOOK off        4  FULL, WM_LOOK off
echo    2  SINGLE, vertex bytes 200   5  FULL, vertex bytes 200
echo    (only one at a time; "2 - Install SINGLE" or "3 - Install FULL" puts the defaults back)
echo.
set "NMU_V="
set /p "NMU_V=Number (1-5, or just Enter to stop): "
if not defined NMU_V goto :end
set "NMU_NAME="
if "%NMU_V%"=="1" set "NMU_NAME=single_nolook"
if "%NMU_V%"=="2" set "NMU_NAME=single_rgb200"
if "%NMU_V%"=="4" set "NMU_NAME=full_nolook"
if "%NMU_V%"=="5" set "NMU_NAME=full_rgb200"
if not defined NMU_NAME echo  Not a number from the list.
if not defined NMU_NAME goto :end
call "%~dp0files\nmu_smoke_tool.cmd" install %NMU_NAME%
if errorlevel 1 goto :end
echo.
echo  Next: start the game, play the same story as before.
:end
echo.
if not defined NMU_NO_PAUSE pause
endlocal
