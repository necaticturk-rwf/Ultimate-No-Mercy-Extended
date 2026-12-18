@echo off
setlocal
title NMU Directing - roll back to M4R2
rem Puts back the M4R2 add-on (0.5.0, the last one approved in the game) and removes the M4.5 test stories.
rem The M4R2 demo and the crowd test stay. Saves, settings and your own stories are never touched.
echo.
echo  Rolling back to NMU Directing M4R2 (add-on 0.5.0)...
call "%~dp0files\nmu_directing_tool.cmd" rollback
echo.
if not defined NMU_NO_PAUSE pause
endlocal
