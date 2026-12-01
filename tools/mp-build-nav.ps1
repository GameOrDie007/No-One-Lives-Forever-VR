# Builds the saved AI navigation (game\VRNav\<fingerprint>.nav, see VRNav.cpp)
# for every multiplayer map, with the dedicated server alone (host\nolfds.exe:
# no window, no sound). Each map is loaded with no bots, the server is stopped
# as soon as its log says the navigation is done, and a line per map is
# printed. A map whose file already exists loads it in no time, so this can be
# run again after a generator change (bump kCacheVersion first).
#
#   .\tools\mp-build-nav.ps1
#   .\tools\mp-build-nav.ps1 -Only Castle_AM

param([string]$Only = '')

$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot -Parent
$Game = Join-Path $Root 'game'
$Exe  = Join-Path $Root 'host\nolfds.exe'
$Logs = Join-Path $Root 'logs\mp-nav'
New-Item -ItemType Directory -Force $Logs | Out-Null
if (Get-Process nolfds -ErrorAction SilentlyContinue) { throw 'nolfds is already running.' }

$maps = @(Get-Content (Join-Path $PSScriptRoot 'mp-maps.txt') | Where-Object { $_ -and $_ -notmatch '^\s*#' })
if ($Only) { $maps = @($maps | Where-Object { $_ -match [regex]::Escape($Only) }) }

foreach ($m in $maps) {
    $type = if ($m -match '\\AssaultMap\\') { 'assault' } else { 'dm' }
    $log = Join-Path $Logs ((Split-Path $m -Leaf) + '.log')
    $p = Start-Process -FilePath $Exe -WorkingDirectory $Game -WindowStyle Hidden -PassThru -ArgumentList @(
        '-type', $type, '-map', "`"$m`"", '-bots', '0', '-quit', '120', '-log', "`"$log`"")
    $line = $null
    for ($i = 0; $i -lt 240 -and -not $line -and -not $p.HasExited; $i++) {
        Start-Sleep -Milliseconds 500
        if (Test-Path $log) {
            $line = Select-String -Path $log -Pattern 'VRNav: (\d+ x \d+ columns|\d+ boxes|world box)' | Select-Object -First 1
            if (-not $line -and (Select-String -Path $log -Pattern 'FAILED|=== CRASH' -Quiet)) { break }
        }
    }
    if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force; $p.WaitForExit(5000) | Out-Null }
    $what = if ($line) { $line.Line.Substring(13) } else { 'NO NAVIGATION LINE - see ' + $log }
    "{0,-34} {1}" -f (Split-Path $m -Leaf), $what
}
