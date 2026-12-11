@echo off
setlocal
rem Builds Cube World Nova from this repository and your own Cube World Alpha. See README.md.
where python.exe >nul 2>nul
if errorlevel 1 (
  echo Python 3.12 or newer is needed. Get it from https://www.python.org/downloads/ and run this again.
  exit /b 1
)
if defined VSCMD_VER goto built_environment
if not exist "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" goto no_compiler
for /f "delims=" %%p in ('where python.exe') do if not defined NOVA_PYTHON_DIR set "NOVA_PYTHON_DIR=%%~dpp"
set "PATH=%NOVA_PYTHON_DIR%;%SystemRoot%\System32;%SystemRoot%;%SystemRoot%\System32\Wbem;%SystemRoot%\System32\WindowsPowerShell\v1.0"
for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do call "%%i\Common7\Tools\VsDevCmd.bat" -arch=x86 -host_arch=x64
:built_environment
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x86" goto no_compiler
python -B "%~dp0nova\tools\build_nova.py" %*
exit /b %errorlevel%
:no_compiler
echo Visual Studio 2022 or later with the "Desktop development with C++" workload is needed to build Nova.
echo The free Build Tools are enough: https://visualstudio.microsoft.com/downloads/
echo Install them, then run this again.
exit /b 1
