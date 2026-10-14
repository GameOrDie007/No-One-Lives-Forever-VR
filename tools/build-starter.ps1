# Builds tools\starter.exe: starts the VR host and the game from starter.txt,
# with no console and no PowerShell (see host\starter\starter.cpp).

$ErrorActionPreference = 'Stop'

$Root = Split-Path $PSScriptRoot -Parent
$Out  = Join-Path $Root 'host\starter.exe'
$Obj  = Join-Path $Root 'build\starter'
New-Item -ItemType Directory -Force $Obj | Out-Null
if (Test-Path $Out) { Remove-Item $Out -Force }

$vcvars = 'C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars64.bat'
if (-not (Test-Path $vcvars)) { throw 'vcvars64.bat not found.' }

$cl = @(
    '/nologo', '/std:c++17', '/EHsc', '/O2', '/W3', '/MT',
    '/DUNICODE', '/D_UNICODE',
    "/Fo:$Obj\", "/Fe:$Out",
    "`"$(Join-Path $Root 'host\starter\starter.cpp')`"",
    '/link', '/SUBSYSTEM:WINDOWS', 'user32.lib'
) -join ' '

Write-Host 'Compiling starter (x64)...' -ForegroundColor Cyan
$output = cmd /c "`"$vcvars`" >nul 2>&1 && cl $cl 2>&1"
$clExit = $LASTEXITCODE
if ($clExit -ne 0 -or -not (Test-Path $Out)) {
    $output | ForEach-Object { Write-Host $_ }
    throw "starter build failed (cl exit $clExit)."
}
$output | Where-Object { $_ -match 'warning' } | ForEach-Object { Write-Host $_ -ForegroundColor Yellow }
"{0}  ->  {1:N0} bytes" -f (Split-Path $Out -Leaf), (Get-Item $Out).Length | Write-Host
Write-Host 'Starter build complete.' -ForegroundColor Green
