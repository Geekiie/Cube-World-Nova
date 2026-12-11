@echo off
rem In a ready-built Nova package this file sits at the top of the package folder.
title Cube World Nova
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0nova\setup\Install-Nova.ps1" %*
echo.
pause
