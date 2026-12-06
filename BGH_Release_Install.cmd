@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "ROOT=C:\GAMES\longshot"
set /p "ROOT=Existing V0.2.2 test folder [C:\GAMES\longshot]: "
set "ROOT=%ROOT:"=%"
set "PY=%ROOT%\deps\windows\python\python.exe"
if not exist "%PY%" (
  echo STOP: Oberon Windows Python not found.
  pause
  exit /b 1
)
choice /C JN /N /M "Proceed? [J/N] "
if errorlevel 2 exit /b 0
"%PY%" -I "%~dp0BGH_Release_Labels.py" install --root "%ROOT%"
set "RC=%ERRORLEVEL%"
if not "%RC%"=="0" echo STOP: Do not transfer a failed or unverified build.
pause
exit /b %RC%
