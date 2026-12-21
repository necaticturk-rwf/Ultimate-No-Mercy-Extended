@echo off
rem Step 2: Bar / Pool Hall (stage 21) and Hallway (stage 20). Only after step 1 gave good Locker Room results.
if not exist "%~dp0NMU_Backstage_Reference_Assets\Locker_Room\asset_manifest.json" (
  echo.
  echo  Run "1 - Extract Locker Room.bat" first and check its previews.
  echo  Step 2 is meant to follow a Locker Room result you have looked at.
  echo.
  pause
  exit /b 1
)
rem (the room list is quoted: cmd.exe treats an unquoted comma as an argument separator, which made "Hallway" look like a ROM path)
call "%~dp0tools\bse.cmd" "Pool_Hall,Hallway" "%~1"
