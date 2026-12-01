# One run of the dedicated server alone (host\nolfds.exe: no window, no sound)
# on one map with bots, then a summary from its log: the navigation it built,
# kills per side, how far each bot walked, and any crash or hang it reported.
#
#   .\tools\mp-server-test.ps1 -Map 'Worlds\Multi\DeathMatch\001ThePad_DM'
#   .\tools\mp-server-test.ps1 -Map 'Worlds\Multi\AssaultMap\03Marrakech_AM' -Type assault

param(
    [Parameter(Mandatory = $true)][string]$Map,
    [ValidateSet('dm', 'assault')][string]$Type = 'dm',
    [int]$Bots = 4,
    [int]$Seconds = 90,
    [string]$Log = ''
)

$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot -Parent
$Game = Join-Path $Root 'game'
$Exe  = Join-Path $Root 'host\nolfds.exe'
if (-not $Log) {
    $dir = Join-Path $Root 'logs\mp-server'
    New-Item -ItemType Directory -Force $dir | Out-Null
    $Log = Join-Path $dir ((Split-Path $Map -Leaf) + '-' + (Get-Date -Format 'HHmmss') + '.log')
}
if (Get-Process nolfds -ErrorAction SilentlyContinue) { throw 'nolfds is already running.' }

$p = Start-Process -FilePath $Exe -WorkingDirectory $Game -WindowStyle Hidden -PassThru -ArgumentList @(
    '-type', $Type, '-map', "`"$Map`"", '-bots', $Bots, '-quit', $Seconds, '-verbose', '-log', "`"$Log`"")
if (-not $p.WaitForExit(($Seconds + 60) * 1000)) { Stop-Process -Id $p.Id -Force; Write-Host 'server did not stop by itself; killed' -ForegroundColor Red }

$l = Get-Content $Log
$nav = $l | Select-String 'VRNav: (\d+ x \d+ columns|\d+ boxes)' | Select-Object -First 1
$hazards = @($l | Select-String 'VRNav: hazard ').Count
$kills = @($l | Select-String 'VRBots: (Bot(\d+)_\d+) was killed by (Bot(\d+)_\d+|\S+)')
$harm = 0; $unity = 0; $other = 0
foreach ($k in $kills) {
    $g = $k.Matches[0].Groups
    if ($g[4].Success) { if ((([int]$g[4].Value) % 2) -eq 1) { $harm++ } else { $unity++ } } else { $other++ }
}

# Distance walked per bot life, from the five-second reports.
$pos = @{}; $walk = @{}
foreach ($m in ($l | Select-String 'VRBots: (Bot\d+_\d+) at \((-?\d+), (-?\d+), (-?\d+)\)')) {
    $n = $m.Matches[0].Groups[1].Value
    $x = [double]$m.Matches[0].Groups[2].Value; $z = [double]$m.Matches[0].Groups[4].Value
    if ($pos.ContainsKey($n)) { $walk[$n] += [Math]::Sqrt(($x - $pos[$n][0]) * ($x - $pos[$n][0]) + ($z - $pos[$n][1]) * ($z - $pos[$n][1])) }
    else { $walk[$n] = 0.0 }
    $pos[$n] = @($x, $z)
}
$moved = @($walk.Values | Where-Object { $_ -gt 100 }).Count
$total = ($walk.Values | Measure-Object -Sum).Sum

"map     : $Map ($Type, $Bots bots, $Seconds s)"
"exit    : " + $(if ($p.HasExited) { $p.ExitCode } else { 'killed' })
"nav     : " + $(if ($nav) { $nav.Line.Substring(13) } else { 'none' })
"kills   : $($kills.Count)  (by H.A.R.M. $harm, by UNITY $unity, other $other)"
"walked  : {0:N0} units in all; {1} of {2} bot lives moved more than 100" -f $total, $moved, $walk.Count
"hazards : $hazards (no floor kept inside them); map deaths: " + @($l | Select-String 'died to').Count
"faults  : " + @($l | Select-String '=== (CRASH|HANG|first-chance)').Count
"log     : $Log"
