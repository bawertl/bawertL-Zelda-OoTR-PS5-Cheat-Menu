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
echo V0.2.2 Apple Design + Diving update; existing V0.2.1 is backed up.
choice /C JN /N /M "Start? [J/N] "
if errorlevel 2 exit /b 0
"%PY%" -I "%~dp0BGH_Design_Update.py" install --root "%ROOT%"
set "RC=%ERRORLEVEL%"
pause
exit /b %RC%
