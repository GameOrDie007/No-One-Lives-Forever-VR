# Builds host\nolfds.exe: the dedicated server with no window (see
# host\server\nolfds.cpp). 32-bit, because server.dll is.

$ErrorActionPreference = 'Stop'

$Root = Split-Path $PSScriptRoot -Parent
$Out  = Join-Path $Root 'host\nolfds.exe'
$Obj  = Join-Path $Root 'build\nolfds'
$Inc  = Join-Path $Root 'src\nolf1-modernizer\LT2\sdk\inc'
New-Item -ItemType Directory -Force $Obj | Out-Null
if (Test-Path $Out) { Remove-Item $Out -Force }

$vcvars = 'C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars32.bat'
if (-not (Test-Path $vcvars)) { throw 'vcvars32.bat not found.' }

$cl = @(
    '/nologo', '/std:c++17', '/EHsc', '/O2', '/W3', '/MT',
    '/D_CRT_SECURE_NO_WARNINGS',
    "/I`"$Inc`"", "/I`"$Inc\compat`"",
    "/Fo:$Obj\", "/Fe:$Out",
    "`"$(Join-Path $Root 'host\server\nolfds.cpp')`"",
    '/link', '/SUBSYSTEM:CONSOLE', '/LARGEADDRESSAWARE'
) -join ' '

Write-Host 'Compiling nolfds (x86)...' -ForegroundColor Cyan
$output = cmd /c "`"$vcvars`" >nul 2>&1 && cl $cl 2>&1"
$clExit = $LASTEXITCODE
if ($clExit -ne 0 -or -not (Test-Path $Out)) {
    $output | ForEach-Object { Write-Host $_ }
    throw "nolfds build failed (cl exit $clExit)."
}
$output | Where-Object { $_ -match 'warning' } | ForEach-Object { Write-Host $_ -ForegroundColor Yellow }
"{0}  ->  {1:N0} bytes" -f (Split-Path $Out -Leaf), (Get-Item $Out).Length | Write-Host
Write-Host 'nolfds build complete.' -ForegroundColor Green
