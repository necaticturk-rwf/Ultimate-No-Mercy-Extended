@echo off
setlocal
rem NMU Original Asset Converter: drag an unpacked original-asset package folder (the one with asset_manifest.json) onto this file.
set "PKG=%~1"
if "%PKG%"=="" (echo Drag the package folder onto this file. & pause & exit /b 1)
set "PY=python"
if exist "%~dp0..\runtime\python.exe" set "PY=%~dp0..\runtime\python.exe"
if exist "%~dp0runtime\python.exe" set "PY=%~dp0runtime\python.exe"
"%PY%" -I "%~dp0convert.py" "%PKG%" "%~dp0out"
echo.
pause
