param([Parameter(Mandatory=$true)][string]$Installation)
$ErrorActionPreference = 'Stop'
$installPath = (Resolve-Path -LiteralPath $Installation).Path
[Environment]::CurrentDirectory = $installPath
# Invoke only the packaged resolver and hash calculator as library methods. This
# test never enters the launcher entry point or the method that creates a child process.
$launcher = Join-Path $installPath 'Cube World Mod Launcher.exe'
$type = [Reflection.Assembly]::Load([IO.File]::ReadAllBytes($launcher)).GetType('Launcher', $true)
$flags = [Reflection.BindingFlags]'NonPublic, Static'
$mods = $type.GetMethod('Resolve', $flags).Invoke($null, $null)
$parameters = [object[]]::new(1)
$parameters[0] = $mods
$type.GetMethod('Pack', $flags).Invoke($null, $parameters)
