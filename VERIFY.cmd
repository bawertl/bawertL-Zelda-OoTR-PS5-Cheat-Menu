@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "ROOT=C:\GAMES\longshot"
set /p "ROOT=Existing Oberon folder [C:\GAMES\longshot] - press ENTER: "
set "ROOT=%ROOT:"=%"
set "PY=%ROOT%\deps\windows\python\python.exe"
if not exist "%PY%" (
  echo STOP: Oberon Windows Python not found.
  pause
  exit /b 1
)
"%PY%" -I "%~dp0src\BGH_Release.py" verify --root "%ROOT%"
set "RC=%ERRORLEVEL%"
if not "%RC%"=="0" echo STOP: Do not transfer a failed or unverified build.
pause
exit /b %RC%
