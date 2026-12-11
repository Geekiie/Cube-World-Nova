@echo off
setlocal
if not defined VSCMD_VER (
  for /f "delims=" %%p in ('where python.exe') do if not defined NOVA_PYTHON_DIR set "NOVA_PYTHON_DIR=%%~dpp"
)
if not defined VSCMD_VER (
  set "PATH=%NOVA_PYTHON_DIR%;%SystemRoot%\System32;%SystemRoot%;%SystemRoot%\System32\Wbem;%SystemRoot%\System32\WindowsPowerShell\v1.0"
  for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do call "%%i\Common7\Tools\VsDevCmd.bat" -arch=x86 -host_arch=x64
)
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x86" (echo An x86 Visual Studio C++ developer environment is required. & exit /b 1)
python "%~dp0build.py" %*
exit /b %errorlevel%
