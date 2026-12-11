@echo off
setlocal
set "CMAKE_BUILD_PARALLEL_LEVEL=1"
if not defined VSCMD_VER (
  for /f "delims=" %%p in ('where python.exe') do if not defined NOVA_QA_PYTHON set "NOVA_QA_PYTHON=%%~dpp"
)
if not defined VSCMD_VER (
  set "PATH=%NOVA_QA_PYTHON%;%SystemRoot%\System32;%SystemRoot%;%SystemRoot%\System32\Wbem;%SystemRoot%\System32\WindowsPowerShell\v1.0"
  for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do call "%%i\Common7\Tools\VsDevCmd.bat" -arch=x86 -host_arch=x64
)
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x86" (echo An x86 Visual Studio environment is required. & exit /b 1)
python "%~dp0compare.py" build-native
exit /b %errorlevel%
