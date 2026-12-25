@echo off
setlocal
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Update-NMU.ps1" %*
set "result=%errorlevel%"
if not "%result%"=="0" echo Islem basarisiz.
pause
exit /b %result%
