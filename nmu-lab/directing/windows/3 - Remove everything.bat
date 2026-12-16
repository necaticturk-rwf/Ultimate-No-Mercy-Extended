@echo off
setlocal
title NMU Directing - remove everything
rem Deletes the NMU Directing add-on and the demo story. Saves, settings and your own stories are never touched.
echo.
echo  Removing NMU Directing and its demo story...
call "%~dp0files\nmu_directing_tool.cmd" remove all
echo.
if not defined NMU_NO_PAUSE pause
endlocal
