# The multiplayer proof, in ONE desk run: the dedicated server (host\nolfds.exe,
# no window) on one map with bots, then one flat game that joins it by address,
# watches for a while and is closed. Everything this starts is closed by its own
# process id; the game's autoexec.cfg is put back afterwards (the engine writes
# the "connect" address into it on exit, and the next launch would join again).
#
# Output: logs\mp-proof\<time>\ with the server log, a picture of the game
# window, and a summary of what the bots did.

param(
    [int]$Bots = 4,
    [string]$Map = 'Worlds\Multi\DeathMatch\001ThePad_DM',
    [int]$ClientSeconds = 90,
    [int]$Port = 27888,
    # Join a server that is already running (e.g. a dedicated server on another
    # machine) instead of starting one here. It is asked for its
    # GameSpy status first; no answer, no game window.
    [string]$Server = ''
)

$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot -Parent
$Game = Join-Path $Root 'game'
$Exe  = Join-Path $Root 'host\nolfds.exe'
$Out  = Join-Path $Root ('logs\mp-proof\' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
$Lock = Join-Path (Split-Path $Root -Parent) '_desk\SCREEN.lock'
New-Item -ItemType Directory -Force $Out | Out-Null

if (-not (Test-Path $Exe)) { throw 'host\nolfds.exe missing: run tools\build-server.ps1' }
foreach ($n in 'lithtech', 'nolfds') {
    if (Get-Process $n -ErrorAction SilentlyContinue) {
        throw "$n is already running - most likely someone is playing. Not starting."
    }
}

# Shared desk lock (several sessions use this PC's screen).
$waited = 0
while (Test-Path $Lock) {
    $age = (Get-Date) - (Get-Item $Lock).LastWriteTime
    if ($age.TotalMinutes -gt 45) { break }
    if ($waited -ge 1800) { throw "SCREEN.lock held for 30 minutes: $(Get-Content $Lock -Raw)" }
    Write-Host "waiting for SCREEN.lock: $(Get-Content $Lock -Raw)" -ForegroundColor Yellow
    Start-Sleep 30; $waited += 30
}
Set-Content $Lock "NOLF multiplayer proof (mp-proof.ps1) $(Get-Date -Format s)"

$cfg = Join-Path $Game 'autoexec.cfg'
$cfgBak = Join-Path $Out 'autoexec.cfg.before'
Copy-Item $cfg $cfgBak

$server = $null
$client = $null
$serverLog = Join-Path $Out 'nolfds.log'
try {
  $connect = "127.0.0.1:$Port"
  if ($Server) {
    $connect = $Server
    $h, $p = $Server -split ':'
    $u = New-Object System.Net.Sockets.UdpClient; $u.Client.ReceiveTimeout = 3000
    $q = [Text.Encoding]::ASCII.GetBytes('\status\'); [void]$u.Send($q, $q.Length, $h, [int]$p)
    $ep = New-Object System.Net.IPEndPoint([Net.IPAddress]::Any, 0)
    try { $st = [Text.Encoding]::ASCII.GetString($u.Receive([ref]$ep)) } catch { $st = '' }
    $u.Close()
    Set-Content (Join-Path $Out 'server-status.txt') $st
    if ($st -notmatch 'hostname') { Write-Host "no status answer from $Server; the game is NOT started." -ForegroundColor Red; return }
    Write-Host "server answers: $st" -ForegroundColor Green
  } else {
    # --- the server, no window ---------------------------------------------------
    $quit = $ClientSeconds + 90
    $srvArgs = @('-type', 'dm', '-map', "`"$Map`"", '-port', $Port, '-bots', $Bots,
              '-name', '"Game Or Die proof"', '-quit', $quit, '-verbose', '-log', "`"$serverLog`"")
    $server = Start-Process -FilePath $Exe -ArgumentList $srvArgs -WorkingDirectory $Game `
                            -WindowStyle Hidden -PassThru `
                            -RedirectStandardOutput (Join-Path $Out 'nolfds.stdout.txt') `
                            -RedirectStandardError (Join-Path $Out 'nolfds.stderr.txt')
    Write-Host "server: pid $($server.Id), $Bots bots, $Map" -ForegroundColor Cyan

    # Wait for the map and the first bot (or a failure).
    $t0 = Get-Date
    $ready = $false
    while (((Get-Date) - $t0).TotalSeconds -lt 60) {
        Start-Sleep 1
        if ($server.HasExited) { break }
        if ((Test-Path $serverLog) -and (Select-String -Path $serverLog -Pattern 'VRBots: Bot\d+_1 .* spawned' -Quiet)) { $ready = $true; break }
        if ((Test-Path $serverLog) -and (Select-String -Path $serverLog -Pattern 'FAILED' -Quiet)) { break }
    }
    if (-not $ready) {
        Write-Host 'server did not reach a spawned bot; the client is NOT started.' -ForegroundColor Red
        return
    }
    Write-Host ('server ready after {0:N0} s' -f ((Get-Date) - $t0).TotalSeconds) -ForegroundColor Green

    # Let the bots play alone for a bit before anyone joins. A server that
    # crashed or stopped answering in that time has said so in its log, and
    # there is then no point in opening the game on the player's screen.
    Start-Sleep 25
    $bad = Select-String -Path $serverLog -Pattern '=== (CRASH|HANG)' -Quiet
    $alive = @(Select-String -Path $serverLog -Pattern ' alive: ').Count
    if ($server.HasExited -or $bad -or $alive -lt 2) {
        Write-Host ("server not healthy (exited={0} fault={1} heartbeats={2}); the game is NOT started." -f $server.HasExited, $bad, $alive) -ForegroundColor Red
        return
    }
  }

    # --- one flat game joins by address ------------------------------------------
    $before = Get-Date
    # The players' own flat launcher (setup.ps1 writes "play-vr.ps1 -Native
    # -Flat"): our renderer. run.ps1 on its own defaults to the retail d3d.ren,
    # and the first two proof runs got a black 640x480 window from it with the
    # game code never loaded.
    $runArgs = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', (Join-Path $PSScriptRoot 'play-vr.ps1'),
                 '-Native', '-Flat', '-Set', "connect=$connect")
    $wrapper = Start-Process powershell -ArgumentList $runArgs -WindowStyle Hidden -PassThru
    for ($i = 0; $i -lt 30 -and -not $client; $i++) {
        Start-Sleep 1
        $client = Get-Process lithtech -ErrorAction SilentlyContinue | Where-Object { $_.StartTime -ge $before } | Select-Object -First 1
    }
    if (-not $client) { Write-Host 'the game did not start.' -ForegroundColor Red; return }
    Write-Host "client: pid $($client.Id)" -ForegroundColor Cyan

    Start-Sleep ([Math]::Min(45, $ClientSeconds))
    try {
        & (Join-Path $PSScriptRoot 'window-shot.ps1') -Out (Join-Path $Out 'client.png') | Out-Host
    } catch { Write-Host "picture failed: $_" -ForegroundColor Yellow }
    if ($ClientSeconds -gt 45) { Start-Sleep ($ClientSeconds - 45) }
}
finally {
    if ($client -and -not $client.HasExited) {
        $client.CloseMainWindow() | Out-Null
        Start-Sleep 3
        if (-not $client.HasExited) { Stop-Process -Id $client.Id -Force }
    }
    if ($server) {
        if ($server.HasExited) { Write-Host "server had exited by itself (code $($server.ExitCode))" -ForegroundColor Yellow }
        else { Stop-Process -Id $server.Id -Force }
    }
    Start-Sleep 1
    Copy-Item $cfgBak $cfg -Force
    if ((Test-Path $Lock) -and ((Get-Content $Lock -Raw) -match 'mp-proof')) { Remove-Item $Lock -Force }

    if (Test-Path $serverLog) {
        $log = Get-Content $serverLog
        $sum = @(
            "spawned : " + ($log | Select-String 'VRBots: .* spawned').Count
            "hunts   : " + ($log | Select-String 'VRBots: .* hunts ').Count
            "killed  : " + ($log | Select-String 'VRBots: .* was killed').Count
            "removed : " + ($log | Select-String 'VRBots: .* was removed').Count
            "clients : " + (($log | Select-String '^\S+ clients: (\d+)' | ForEach-Object { $_.Matches[0].Groups[1].Value }) -join ' -> ')
            "failed  : " + ($log | Select-String 'FAILED').Count
            "faults  : " + ($log | Select-String '=== (CRASH|HANG|first-chance)').Count
        )
        $sum | Set-Content (Join-Path $Out 'summary.txt')
        $sum | ForEach-Object { Write-Host $_ }
    }
    Write-Host "output: $Out" -ForegroundColor Green
}
