@echo off
setlocal
title NMU Asset Smoke Test - remove
rem Deletes the smoke test add-on (nmu_asset_smoke.nrm, every copy) and its three test stories. Nothing else.
echo.
call "%~dp0files\nmu_smoke_tool.cmd" remove
echo.
echo  Done. Start the game once more so it forgets the add-on.
echo.
if not defined NMU_NO_PAUSE pause
endlocal
