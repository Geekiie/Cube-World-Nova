@echo off
title Cube World Nova
rem Drag this download's files, or its whole folder, into your Cube World Alpha folder, then run this.
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0nova\setup\Install-Nova.ps1" -Open %*
echo.
pause
