@echo off
setlocal
if "%~4"=="" (
 echo Usage: Build-Native client^|server module.cpp output.dll moduleName
 echo The C entry point must be luaopen_moduleName.
 exit /b 2
)
set "NOVA_HOST=NovaCube"
set "NOVA_ROLE="
if /i "%~1"=="server" (
 set "NOVA_HOST=NovaServer"
 set "NOVA_ROLE=/DCUBE_SERVER"
) else if /i not "%~1"=="client" (
 echo Expected client or server.
 exit /b 2
)
set "NOVA_SRC=%~f2"
set "NOVA_DEST=%~f3"
set "NOVA_MODULE=%~4"
if not defined VSCMD_VER (
 set "PATH=%SystemRoot%\System32;%SystemRoot%;%SystemRoot%\System32\Wbem;%SystemRoot%\System32\WindowsPowerShell\v1.0"
 for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do call "%%i\Common7\Tools\VsDevCmd.bat" -arch=x86 -host_arch=x64
)
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x86" (echo Expected an x86 MSVC developer environment. & exit /b 2)
set "NOVA_BUILD=%TEMP%\nova-module-%RANDOM%-%RANDOM%"
mkdir "%NOVA_BUILD%" || exit /b 1
pushd "%NOVA_BUILD%" || exit /b 1
cl /nologo /LD /MD /O2 /std:c++17 /EHsc /DNOMINMAX /DWIN32_LEAN_AND_MEAN /DNDEBUG /D_CRT_SECURE_NO_WARNINGS /DLUA_BUILD_AS_DLL %NOVA_ROLE% /I"%~dp0include" /I"%~dp0plasma\include" "%NOVA_SRC%" "%~dp0nova-lua.lib" "%~dp0%NOVA_HOST%.lib" /link /out:module.dll /export:luaopen_%NOVA_MODULE%
if errorlevel 1 (popd & exit /b 1)
copy /y module.dll "%NOVA_DEST%" >nul
set "NOVA_RESULT=%ERRORLEVEL%"
popd
exit /b %NOVA_RESULT%
