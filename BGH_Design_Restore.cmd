@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "ROOT=C:\GAMES\longshot"
set /p "ROOT=Existing V0.2.1 Longshot folder [C:\GAMES\longshot]: "
set "ROOT=%ROOT:"=%"
set "PY=%ROOT%\deps\windows\python\python.exe"
if not exist "%PY%" (
  echo STOP: Oberon Windows Python not found.
  pause
  exit /b 1
)
echo Close all build processes first.
choice /C JN /N /M "Restore? [J/N] "
if errorlevel 2 exit /b 0
"%PY%" -I "%~dp0BGH_Design_Update.py" restore --root "%ROOT%"
set "RC=%ERRORLEVEL%"
pause
exit /b %RC%
