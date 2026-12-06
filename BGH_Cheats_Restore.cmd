@echo off
setlocal EnableExtensions DisableDelayedExpansion
 title bawertL Zelda OoTR Cheat Menu V0.2.1
 echo bawertL Zelda OoTR Cheat Menu V0.2.1 - Public Beta
 echo.
set "ROOT=C:\GAMES\longshot"
set /p "ROOT=Longshot Oberon folder [C:\GAMES\longshot]: "
set "ROOT=%ROOT:"=%"
set "PY=%ROOT%\deps\windows\python\python.exe"
if not exist "%PY%" (
  echo STOP: Oberon Windows Python not found. Check the folder.
  pause
  exit /b 1
)
echo Restore backed-up local files from the standalone installer.
choice /C JN /N /M "Restore? [J/N] "
if errorlevel 2 exit /b 0
"%PY%" -I "%~dp0BGH_Apply.py" restore --root "%ROOT%"
set "RC=%ERRORLEVEL%"
if not "%RC%"=="0" echo STOP: Do not transfer a failed or unverified build.
pause
exit /b %RC%
