# From a developer checkout only. Players just run the resulting standalone executable.
[CmdletBinding()]
param([string]$Output, [string]$Sdk)
$ErrorActionPreference = 'Stop'
if (!$Output) { $Output = Join-Path $PSScriptRoot 'Update Nova.exe' }
if (!$Sdk) { $Sdk = Join-Path $PSScriptRoot '..\sdk' }
[Diagnostics.Process]::GetCurrentProcess().PriorityClass = 'BelowNormal'
$source = [IO.File]::ReadAllText((Join-Path $PSScriptRoot 'Install-Nova.ps1'))
$code = [regex]::Match($source, "(?ms)-TypeDefinition @'\r?\n(.*?)^'@").Groups[1].Value
if (!$code.Contains('class Setup')) { throw 'Missing installer library.' }
if ($code.Contains('#NOVADISK#')) {
    $code = $code.Replace('#NOVADISK#',[IO.File]::ReadAllText((Join-Path $Sdk 'NovaDisk.cs')))
}
$tmp = Join-Path ([IO.Path]::GetTempPath()) ('NovaSetup-' + [guid]::NewGuid().ToString('N') + '.cs')
try {
    [IO.File]::WriteAllText($tmp,$code)
    $csc = Join-Path $env:windir 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
    if (!(Test-Path -LiteralPath $csc)) { $csc = Join-Path $env:windir 'Microsoft.NET\Framework\v4.0.30319\csc.exe' }
    & $csc /nologo /target:exe /optimize+ /platform:anycpu /r:System.Web.Extensions.dll /r:System.IO.Compression.dll "/out:$Output" $tmp (Join-Path $PSScriptRoot 'UpdateNova.cs')
    if ($LASTEXITCODE -ne 0) { throw 'Could not build the updater.' }
} finally {
    Remove-Item -LiteralPath $tmp -ErrorAction SilentlyContinue
}
