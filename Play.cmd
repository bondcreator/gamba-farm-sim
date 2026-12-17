@echo off
setlocal
cd /d "%~dp0"
if not defined UE_ROOT set "UE_ROOT=%USERPROFILE%\Epic Games\UE_5.9"
if not exist "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" set "UE_ROOT=%ProgramFiles%\Epic Games\UE_5.9"
if not exist "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" (
  echo Set UE_ROOT to the Unreal Engine 5.9 installation folder.
  pause
  exit /b 1
)
if not exist "Binaries\Win64\UnrealEditor-LastAcre.dll" goto build
if /i "%~1"=="build" goto build
goto launch
:build
call "%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" LastAcreEditor Win64 Development -Project="%~dp0LastAcre.uproject" -WaitMutex
if errorlevel 1 (
  echo Build failed. See the diagnostics above.
  pause
  exit /b 1
)
:launch
start "Gamba Farm Sim" "%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0LastAcre.uproject" -game -NoLiveCoding -windowed -ResX=1600 -ResY=900
