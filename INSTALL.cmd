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
echo V0.2.6 - 16 functions + Easy Mode + DE/EN. Test; standalone or update.
choice /C JN /N /M "Proceed? [J/N] "
if errorlevel 2 exit /b 0
"%PY%" -I "%~dp0src\BGH_V026.py" install --root "%ROOT%"
set "RC=%ERRORLEVEL%"
if not "%RC%"=="0" echo STOP: Do not transfer a failed or unverified build.
pause
exit /b %RC%
