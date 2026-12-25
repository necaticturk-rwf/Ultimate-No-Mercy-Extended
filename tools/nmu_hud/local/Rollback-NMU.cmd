@echo off
call "%~dp0Update-NMU.cmd" -Rollback %*
exit /b %errorlevel%
