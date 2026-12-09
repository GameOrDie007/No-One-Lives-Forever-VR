# No One Lives Forever VR: install, uninstall and log collection, in one script.
#
# It finds YOUR copy of No One Lives Forever, Game of the Year edition (an
# installed game folder, the two GOTY discs or their .iso files, or a .zip of an
# installed folder; the usual folders and the Windows list of installed
# programs are searched first), and makes a VR folder inside the game's own
# folder: <game>\VR.  The VR game runs from its own copy of the game in
# VR\game, so your original is never written to.  No game data ships with this
# port: everything comes from your own copy.
#
#   Setup.bat           install (or update): this script with no switch
#   Uninstall.bat       -Uninstall: removes everything it installed; your saved
#                       games, settings and Game Tome notes are kept
#   Collect logs.bat    -Collect: zips the logs onto your desktop to send us
#
# Safe to run again at any time: it never overwrites a saved game, a setting or
# a note.  An earlier version's "game" folder dropped on Setup.bat brings its
# saved games and settings with it.
#
# For tools and hubs (the same switches in every Game Or Die port):
#   -Quiet              no questions, no pause, no Explorer window
#   -GamePath <folder>  install for this game folder (or a disc, an .iso, a
#                       .zip); several separated by ';'; no searching
#   -Json               print the result as JSON on stdout (nothing else)
#   -Detect             change nothing; report the game and the install
#   -AddToSteam         with -Quiet: add the Steam library entry
#   -CloseSteam         with -Quiet: close Steam to write it (restarted after)
#   -NoSteam, -NoShortcuts   skip the Steam entry / the desktop shortcut
# Exit codes: 0 done, 1 no game found, 2 error.

[CmdletBinding(PositionalBinding = $false)]
param(
    [switch] $Uninstall,
    [switch] $Collect,
    [switch] $Detect,
    [switch] $Quiet,
    [switch] $Json,
    [string[]] $GamePath,
    [switch] $AddToSteam,
    [switch] $CloseSteam,
    [switch] $NoSteam,
    [switch] $NoShortcuts,
    # Tests: no questions; only the folders given; a stand-in Steam folder.
    [switch] $NoPrompt,
    [switch] $NoSearch,
    [string] $SteamRoot,
    # Tests: put the VR folder here instead of in the game's folder.
    [string] $InstallTo,
    # Skip the one launch of the original game that builds its font cache.
    [switch] $NoFontSeed,
    # Tests: do not look for an earlier version's saves.
    [switch] $NoPrevious,
    # Older names for -GamePath, kept so earlier instructions still work.
    [string] $Install,
    [string] $Cd1,
    [string] $Cd2,
    # Folders dropped on Setup.bat arrive as bare arguments; collected here,
    # so none is bound to a switch by position.
    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]] $Dropped
)

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'

$Product = 'No One Lives Forever VR'
$ProductFile = 'No One Lives Forever VR'
$Version = '1.4.5'

$Title = 'No One Lives Forever VR'
$GameName = 'No One Lives Forever'
$Launcher = 'No One Lives Forever VR.cmd'
$FlatLauncher = 'No One Lives Forever (flat).cmd'
$ShortcutName = 'No One Lives Forever VR.lnk'

if ($Quiet -or $Json) { $NoPrompt = $true }
$Dropped = @($Dropped | Where-Object { $_ -and -not $_.StartsWith('-') })
foreach ($p in @($Install, $Cd1, $Cd2)) { if ($p) { $Dropped += $p } }
if ($GamePath) { $NoSearch = $true; $Dropped = @($Dropped) + @($GamePath | ForEach-Object { $_ -split ';' } | Where-Object { $_ }) }

# ProviderPath, not Path: on a network share .Path carries a PowerShell
# provider prefix that .NET file calls refuse.
$Here = (Resolve-Path -LiteralPath $PSScriptRoot).ProviderPath
# Run from the download, the VR files sit in files\ beside this script; run from
# an installed VR folder (Uninstall, Collect logs), this script sits in VR\tools.
$Package = $null
if (Test-Path -LiteralPath (Join-Path $Here 'game\Modernizer.rez')) { $Package = $Here }
# A zip unpacked with Explorer marks every file inside as downloaded from the
# internet, and copies keep the mark. Windows then stops the VR host at launch
# behind a security prompt that a player in a headset never sees, and the start
# fails with "the operation was canceled by the user". The player chose to run
# this package; clearing the mark on its own files is what Unblock in the
# file's Properties does, by hand.
if ($Package) {
    try { Get-ChildItem -LiteralPath $Package -Recurse -File -ErrorAction SilentlyContinue | Unblock-File -ErrorAction SilentlyContinue } catch { }
}

# The player's own, never removed: saved games (and the online record in
# Save), settings, the Holodeck's fit, the Game Tome's notes and ribbon.
$Keep = @('game\Save', 'game\autoexec.cfg', 'game\vrobserver.cfg', 'game\nolf-calibration.txt', 'GameTome\ink.txt', 'GameTome\place.txt')

# --- the log --------------------------------------------------------------------

$Mode = 'install'
if ($Uninstall) { $Mode = 'uninstall' }
if ($Collect)   { $Mode = 'collect' }
if ($Detect)    { $Mode = 'detect' }
$LogFile = Join-Path ([System.IO.Path]::GetTempPath()) ('nolf-vr-' + $Mode + '.txt')
if ($Mode -eq 'install' -and $Package) { $LogFile = Join-Path $Here 'setup-log.txt' }

$Result = [ordered]@{ product = $Product; version = $Version; mode = $Mode; result = 'ok' }

function Say([string] $m, [string] $color) {
    if ($Json) { return }	# stdout carries the JSON alone
    if ($color) { Write-Host $m -ForegroundColor $color } else { Write-Host $m }
}
function Log([string] $m, [string] $color) {
    # Line by line from the start, so a failure part-way still leaves a log.
    Add-Content -LiteralPath $LogFile -Value $m -Encoding UTF8
    Say $m $color
}
Set-Content -LiteralPath $LogFile -Value ($Product + ' ' + $Version + ' ' + $Mode + ', ' + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss')) -Encoding UTF8

$MountedIsos = New-Object System.Collections.Generic.List[string]
function Unmount-All {
    foreach ($iso in $MountedIsos) { try { Dismount-DiskImage -ImagePath $iso -ErrorAction SilentlyContinue | Out-Null } catch { } }
    $MountedIsos.Clear()
}

function Finish([int] $code) {
    Unmount-All
    if ($Json) {
        $Result['exitCode'] = $code
        $Result['games'] = @(Game-Status)
        Write-Output ($Result | ConvertTo-Json -Depth 5)
    }
    exit $code
}
trap {
    Log ''
    Log ('ERROR: ' + $_.Exception.Message)
    Log ('  at ' + $_.InvocationInfo.PositionMessage)
    Log ''
    Log 'Setup stopped.  Run "Collect logs.bat" and send us the file it makes.'
    Unmount-All
    $Result['result'] = 'error'
    $Result['error'] = $_.Exception.Message
    if ($Json) { $Result['exitCode'] = 2; Write-Output ($Result | ConvertTo-Json -Depth 5) }
    exit 2
}

function Banner([string] $what) {
    Say ''
    Say ('  ' + $Product + ' ' + $Version + ': ' + $what) 'Cyan'
    Say ('  ' + ('-' * ($Product.Length + $Version.Length + $what.Length + 3)))
    Say ''
}

function Ask-YesNo([string] $q) {
    if ($NoPrompt) { return $false }
    try { if ([Console]::IsInputRedirected) { return $false } } catch { }
    $a = Read-Host ('  ' + $q + ' [Y/n]')
    if ($null -eq $a) { return $false }
    return -not ($a.Trim() -match '^(n|no)$')
}

# --- finding the game -------------------------------------------------------------

# A path from two parts, as text.  Join-Path asks the drive to exist, so one
# folder on a drive that is gone stopped the whole search; this never fails.
function Combine-Path([string] $a, [string] $b) {
    try { return [System.IO.Path]::Combine($a, $b) } catch { return '' }
}

# Each source is told apart by a file only it has, at the size only it has.
$ID_NOLF_REZ  = 618254258      # Data\NOLF.REZ, disc 2
$ID_NOLF2_REZ = 300703727      # Data\NOLF2.REZ, disc 1

function Size-Of([string] $path) {
    try { if (-not (Test-Path -LiteralPath $path)) { return -1 } } catch { return -1 }
    return (Get-Item -LiteralPath $path).Length
}
function Has-File([string] $root, [string] $rel, [long] $expect) {
    $s = Size-Of (Combine-Path $root $rel)
    if ($s -lt 0) { return $false }
    if ($expect -gt 0 -and $s -ne $expect) { return $false }
    return $true
}

# Whatever was handed in, as a readable folder: a folder, a mounted .iso, or
# an expanded .zip.
function Resolve-Source([string] $path) {
    if ([string]::IsNullOrWhiteSpace($path)) { return $null }
    $path = $path.Trim().Trim('"').TrimEnd('\')
    $ok = $false
    try { $ok = Test-Path -LiteralPath $path } catch { }
    if (-not $ok) { return $null }
    $item = Get-Item -LiteralPath $path
    if ($item.PSIsContainer) { return $item.FullName }
    switch ($item.Extension.ToLower()) {
        '.iso' {
            try {
                $img = Mount-DiskImage -ImagePath $item.FullName -PassThru -ErrorAction Stop
                $MountedIsos.Add($item.FullName)
                Start-Sleep -Milliseconds 400
                $vol = $img | Get-Volume
                if ($vol.DriveLetter) { return ($vol.DriveLetter + ':\') }
            } catch { Log ('  could not mount ' + $item.Name + ': ' + $_.Exception.Message) }
            return $null
        }
        '.zip' {
            $tmp = Combine-Path ([System.IO.Path]::GetTempPath()) ('nolfvr_' + [Guid]::NewGuid().ToString('N').Substring(0, 8))
            [System.IO.Directory]::CreateDirectory($tmp) | Out-Null
            Log ('  expanding ' + $item.Name)
            Expand-Archive -LiteralPath $item.FullName -DestinationPath $tmp -Force
            $inner = @(Get-ChildItem -LiteralPath $tmp -Directory)
            if (-not (Test-Path -LiteralPath (Combine-Path $tmp 'lithtech.exe')) -and $inner.Count -eq 1) { return $inner[0].FullName }
            return $tmp
        }
    }
    return $null
}

# What a folder is: an installed game (NOLF.rez beside lithtech.exe), an
# earlier NOLF VR's game folder (that and our client), disc 1 or 2, or a folder
# of the two .iso files.
function Classify([string] $root) {
    if (-not $root) { return $null }
    if ((Test-Path -LiteralPath (Combine-Path $root 'NOLF.rez')) -and (Test-Path -LiteralPath (Combine-Path $root 'lithtech.exe'))) {
        if ((Test-Path -LiteralPath (Combine-Path $root 'Modernizer.rez')) -and (Test-Path -LiteralPath (Combine-Path $root 'd3dstub.ren'))) { return 'Previous' }
        return 'Install'
    }
    # Disc 2's Game folder has lithtech.exe and no game data; an earlier NOLF
    # VR's folder has a game folder too, with the data in it.
    if ((Has-File $root 'Data\NOLF.REZ' $ID_NOLF_REZ) -or ((Test-Path -LiteralPath (Combine-Path $root 'Game\lithtech.exe')) -and
        -not (Test-Path -LiteralPath (Combine-Path $root 'Game\NOLF.rez')))) { return 'Disc2' }
    if (Has-File $root 'Data\NOLF2.REZ' $ID_NOLF2_REZ) { return 'Disc1' }
    if (@(Get-ChildItem -LiteralPath $root -Filter '*.iso' -File -ErrorAction SilentlyContinue).Count -ge 2) { return 'IsoFolder' }
    return $null
}

$Sources = @{}
function Offer([string] $path, [bool] $quietIfNot) {
    # The VR folder itself is never a source.
    if ($path -and (Split-Path -Leaf $path.TrimEnd('\')) -ieq 'VR' -and (Test-Path -LiteralPath (Combine-Path $path 'install-manifest.txt'))) { return }
    $r = Resolve-Source $path
    if (-not $r) { if (-not $quietIfNot) { Log ('  not found: ' + $path) }; return }
    $kind = Classify $r
    if (-not $kind) {
        # A game folder dropped one level too high (the folder holding it).
        foreach ($d in @(Get-ChildItem -LiteralPath $r -Directory -ErrorAction SilentlyContinue | Where-Object { $_.Name -ne 'VR' })) {
            $k = Classify $d.FullName
            if ($k -eq 'Install' -or $k -eq 'Previous') { $r = $d.FullName; $kind = $k; break }
        }
    }
    if (-not $kind) { if (-not $quietIfNot) { Log ('  not a No One Lives Forever install or disc: ' + $path) }; return }
    if ($kind -eq 'IsoFolder') {
        foreach ($iso in @(Get-ChildItem -LiteralPath $r -Filter '*.iso' -File)) { Offer $iso.FullName $true }
        return
    }
    if (-not $Sources.ContainsKey($kind)) {
        $Sources[$kind] = $r
        Log ('  ' + $kind + ': ' + $r)
    }
}

function Have-Enough { return ($Sources.ContainsKey('Install') -or $Sources.ContainsKey('Previous') -or ($Sources.ContainsKey('Disc1') -and $Sources.ContainsKey('Disc2'))) }

$Searched = $false
$PreviousGiven = $false
function Search-Game {
    if ($Searched) { return }
    $script:Searched = $true
    foreach ($d in $Dropped) { Offer $d $false }
    if ($Sources.ContainsKey('Previous')) { $script:PreviousGiven = $true }
    if ($NoSearch -or $Sources.ContainsKey('Install')) { return }

    $guesses = New-Object System.Collections.Generic.List[string]
    # Beside this download (a VR folder inside the game's folder, or the zip
    # unpacked next to the game).
    if ($Package) { $guesses.Add((Split-Path -Parent (Split-Path -Parent $Here))) }
    if ((Split-Path -Leaf $Here) -ieq 'tools') { $guesses.Add((Split-Path -Parent (Split-Path -Parent $Here))) }
    # The Windows list of installed programs: disc installs, other stores.
    foreach ($k in @('HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall',
                     'HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall',
                     'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall')) {
        try {
            foreach ($e in Get-ChildItem -LiteralPath $k -ErrorAction Stop) {
                $p = Get-ItemProperty -LiteralPath $e.PSPath
                if ($p.DisplayName -match 'No One Lives Forever' -and $p.DisplayName -notmatch 'VR' -and $p.InstallLocation) { $guesses.Add($p.InstallLocation) }
            }
        } catch { }
    }
    # The usual folders on every drive.
    foreach ($pf in @($env:ProgramFiles, ${env:ProgramFiles(x86)})) {
        if (-not $pf) { continue }
        foreach ($sub in @('Fox\No One Lives Forever', 'GOG Galaxy\Games\No One Lives Forever', 'Monolith\No One Lives Forever', 'No One Lives Forever')) { $guesses.Add((Combine-Path $pf $sub)) }
    }
    $drives = @()
    try { $drives = [System.IO.DriveInfo]::GetDrives() | Where-Object { $_.DriveType -eq 'Fixed' -and $_.IsReady } | ForEach-Object { $_.RootDirectory.FullName } } catch { $drives = @('C:\') }
    foreach ($dr in $drives) {
        foreach ($sub in @('Games\No One Lives Forever', 'GOG Games\No One Lives Forever', 'Program Files (x86)\Fox\No One Lives Forever',
                           'Downloadable Games\No One Lives Forever', 'No One Lives Forever', 'NOLF', 'Games\NOLF')) {
            $guesses.Add((Combine-Path $dr $sub))
        }
    }
    foreach ($g in $guesses) {
        if (-not $g) { continue }
        $ok = $false
        try { $ok = (Test-Path -LiteralPath (Combine-Path $g 'lithtech.exe')) -and (Test-Path -LiteralPath (Combine-Path $g 'NOLF.rez')) } catch { }
        if ($ok -and (Classify $g) -eq 'Install') { Offer $g $true; break }
    }
}

# An earlier No One Lives Forever VR (1.2 and before ran from wherever its zip
# was unpacked, with the game and the saves in its "game" folder), so a player
# updating keeps their saves without having to find it.  The usual places, two
# folders deep: the desktop, Documents, Downloads, each drive and its Games
# folder.  The newest by its saves wins.  Installed VR folders (1.3 on) are not
# earlier versions: they hold an install-manifest.txt.
function Find-Previous {
    $roots = New-Object System.Collections.Generic.List[string]
    foreach ($r in @([Environment]::GetFolderPath('Desktop'), [Environment]::GetFolderPath('MyDocuments'), (Combine-Path $env:USERPROFILE 'Downloads'))) {
        if ($r) { $roots.Add($r) }
    }
    try {
        foreach ($dr in ([System.IO.DriveInfo]::GetDrives() | Where-Object { $_.DriveType -eq 'Fixed' -and $_.IsReady })) {
            $roots.Add($dr.RootDirectory.FullName); $roots.Add((Combine-Path $dr.RootDirectory.FullName 'Games'))
        }
    } catch { }
    $best = $null; $bestTime = [datetime]::MinValue
    foreach ($root in $roots) {
        $cands = New-Object System.Collections.Generic.List[string]
        foreach ($d in @(Get-ChildItem -LiteralPath $root -Directory -ErrorAction SilentlyContinue)) {
            $cands.Add($d.FullName)
            foreach ($e in @(Get-ChildItem -LiteralPath $d.FullName -Directory -ErrorAction SilentlyContinue)) { $cands.Add($e.FullName) }
        }
        foreach ($c in $cands) {
            $g = Combine-Path $c 'game'
            $ok = $false
            try { $ok = (Test-Path -LiteralPath (Combine-Path $g 'Modernizer.rez')) -and -not (Test-Path -LiteralPath (Combine-Path $c 'install-manifest.txt')) } catch { }
            if (-not $ok -or (Classify $g) -ne 'Previous') { continue }
            $t = (Get-Item -LiteralPath $g).LastWriteTime
            $s = Combine-Path $g 'Save'
            if (Test-Path -LiteralPath $s) { $t = (Get-Item -LiteralPath $s).LastWriteTime }
            if ($t -gt $bestTime) { $best = $g; $bestTime = $t }
        }
    }
    return $best
}

# A dropped line, split the way Windows writes it: each path quoted when it has
# a space.  A path typed by hand may have spaces and no quotes, so the whole
# line is tried as one path first.
function Split-DropLine([string] $line) {
    $whole = $line.Trim().Trim('"')
    $isOne = $false
    try { $isOne = Test-Path -LiteralPath $whole } catch { }
    if ($isOne) { return @($whole) }
    $parts = @()
    foreach ($m in [regex]::Matches($line, '"([^"]+)"|(\S+)')) {
        $v = if ($m.Groups[1].Success) { $m.Groups[1].Value } else { $m.Groups[2].Value }
        if ($v) { $parts += $v }
    }
    return $parts
}

# The drag-and-drop fallback: say what is needed, take what is dragged onto this
# window, say what is still missing.
function Ask-Source {
    if ($NoPrompt) { return }
    try { if ([Console]::IsInputRedirected) { return } } catch { }
    Say ''
    Say '  No One Lives Forever was not found.' 'Yellow'
    Say '  Setup needs ONE of these:'
    Say '    - your installed game folder (the one with lithtech.exe and NOLF.rez in it)'
    Say '    - BOTH Game of the Year discs: nolf_goty_cd1.iso and nolf_goty_cd2.iso,'
    Say '      or the discs themselves in the drive'
    Say '    - an earlier No One Lives Forever VR''s "game" folder (brings your saves)'
    Say ''
    while (-not (Have-Enough)) {
        $line = Read-Host '  Drag it onto this window and press Enter (or just Enter to stop)'
        if ($null -eq $line) { return }
        $line = $line.Trim()
        if (-not $line) { return }
        Add-Content -LiteralPath $LogFile -Value ('  dropped: ' + $line) -Encoding UTF8
        foreach ($d in (Split-DropLine $line)) { Offer $d $false }
        if (-not (Have-Enough)) {
            if ($Sources.ContainsKey('Disc1')) { Say '  Still needed: disc 2 (nolf_goty_cd2.iso, or the second disc).' 'Yellow' }
            elseif ($Sources.ContainsKey('Disc2')) { Say '  Still needed: disc 1 (nolf_goty_cd1.iso, or the first disc).' 'Yellow' }
        }
    }
}

# Where the VR folder goes: inside the installed game's folder; with only the
# discs (or that folder not writable), in Documents, or in Games under the user
# folder when OneDrive keeps Documents.
function VR-Home {
    if ($Sources.ContainsKey('Install')) { return (Combine-Path $Sources['Install'] 'VR') }
    return $null
}
function Fallback-Home {
    $doc = [Environment]::GetFolderPath('MyDocuments')
    if ($doc -match 'OneDrive') { return (Combine-Path (Combine-Path $env:USERPROFILE 'Games') $ProductFile) }
    return (Combine-Path $doc $ProductFile)
}
function Can-Write([string] $dir) {
    try {
        [System.IO.Directory]::CreateDirectory($dir) | Out-Null
        $probe = Combine-Path $dir 'write-test.tmp'
        [System.IO.File]::WriteAllText($probe, 'x')
        Remove-Item -LiteralPath $probe -Force
        return $true
    } catch { return $false }
}

# Every VR folder this PC has: the one this script runs from, the game's, and
# the fallback.
function Installed-VRFolders {
    $list = New-Object System.Collections.Generic.List[string]
    $add = {
        param($p)
        if (-not $p) { return }
        foreach ($x in $list) { if ($x -ieq $p) { return } }
        if (Test-Path -LiteralPath (Join-Path $p 'install-manifest.txt')) { $list.Add($p) }
    }
    if ((Split-Path -Leaf $Here) -ieq 'tools') { & $add (Split-Path -Parent $Here) }
    if ($InstallTo) { & $add $InstallTo }
    $gameVr = VR-Home
    if ($gameVr) { & $add $gameVr }
    & $add (Fallback-Home)
    foreach ($p in Remembered-VRFolders) { & $add $p }
    return $list
}

# THE INSTALLS THIS PC HAS, remembered in the player's own app data: one made in
# an earlier version's folder (anywhere the player unzipped it) is found again
# by -Detect, Uninstall and Collect logs with no search. Tests keep theirs apart.
function Remembered-File {
    if ($InstallTo -or $NoPrevious) {
        # Tests: a list beside the folders under test, so two installs in one run
        # and the runs before it never see each other's.
        $base = $InstallTo
        if (-not $base -and $Dropped.Count) { $base = $Dropped[0] }
        if ($base) { return (Combine-Path (Split-Path -Parent $base.TrimEnd('\')) 'nolf-vr-test-installs.txt') }
        return (Combine-Path ([System.IO.Path]::GetTempPath()) 'nolf-vr-test-installs.txt')
    }
    return (Combine-Path (Combine-Path $env:LOCALAPPDATA 'Game Or Die') ($ProductFile + ' installs.txt'))
}
function Remembered-VRFolders {
    $f = Remembered-File
    if (-not (Test-Path -LiteralPath $f)) { return @() }
    return @(Get-Content -LiteralPath $f | Where-Object { $_ -and (Test-Path -LiteralPath (Combine-Path $_ 'install-manifest.txt')) })
}
function Remember-VRFolder([string] $vr, [bool] $add) {
    $f = Remembered-File
    $list = @(Remembered-VRFolders | Where-Object { $_ -ine $vr })
    if ($add) { $list += $vr }
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $f) | Out-Null
    Set-Content -LiteralPath $f -Value $list -Encoding UTF8
}

function Desktop { return [Environment]::GetFolderPath('Desktop') }

# --- the Steam library -----------------------------------------------------------
#
# Steam keeps the games added with "Add a Non-Steam Game" in a binary file,
# userdata\<account>\config\shortcuts.vdf, one per Steam account on this PC.
# It reads it when it starts and writes it when it exits, so it must not be
# running while this one is changed.  Every other entry is kept byte for byte.

function Steam-Dir {
    if ($SteamRoot) { return $SteamRoot }
    foreach ($k in @('HKCU:\Software\Valve\Steam', 'HKLM:\SOFTWARE\WOW6432Node\Valve\Steam', 'HKLM:\SOFTWARE\Valve\Steam')) {
        try {
            $v = Get-ItemProperty -LiteralPath $k -ErrorAction Stop
            foreach ($p in @($v.SteamPath, $v.InstallPath)) {
                if ($p -and (Test-Path -LiteralPath ($p -replace '/', '\'))) { return ($p -replace '/', '\') }
            }
        } catch { }
    }
    return $null
}

# Binary VDF: 0x00 a map (key, entries, 0x08), 0x01 a string, 0x02 an int32,
# 0x07 a uint64, all keys and strings UTF-8 ending in 0x00.
function Vdf-ReadString([byte[]] $b, [ref] $i) {
    $start = $i.Value
    while ($b[$i.Value] -ne 0) { $i.Value++ }
    $s = [System.Text.Encoding]::UTF8.GetString($b, $start, $i.Value - $start)
    $i.Value++
    return $s
}
function Vdf-ReadMap([byte[]] $b, [ref] $i) {
    $entries = New-Object System.Collections.ArrayList
    while ($true) {
        if ($i.Value -ge $b.Length) { throw 'shortcuts.vdf ends early' }
        $t = $b[$i.Value]; $i.Value++
        if ($t -eq 8) { return ,$entries }
        $k = Vdf-ReadString $b $i
        switch ($t) {
            0 { $v = Vdf-ReadMap $b $i }
            1 { $v = Vdf-ReadString $b $i }
            2 { $v = [BitConverter]::ToInt32($b, $i.Value); $i.Value += 4 }
            7 { $v = [BitConverter]::ToUInt64($b, $i.Value); $i.Value += 8 }
            default { throw ('shortcuts.vdf has a value type this does not know (' + $t + '); left alone') }
        }
        [void]$entries.Add(@{ T = [int]$t; K = $k; V = $v })
    }
}
function Vdf-Write($entries, [System.IO.MemoryStream] $ms) {
    foreach ($e in $entries) {
        $ms.WriteByte([byte]$e.T)
        $kb = [System.Text.Encoding]::UTF8.GetBytes($e.K); $ms.Write($kb, 0, $kb.Length); $ms.WriteByte(0)
        switch ($e.T) {
            0 { Vdf-Write $e.V $ms; $ms.WriteByte(8) }
            1 { $vb = [System.Text.Encoding]::UTF8.GetBytes([string]$e.V); $ms.Write($vb, 0, $vb.Length); $ms.WriteByte(0) }
            2 { $vb = [BitConverter]::GetBytes([int32]$e.V); $ms.Write($vb, 0, 4) }
            7 { $vb = [BitConverter]::GetBytes([uint64]$e.V); $ms.Write($vb, 0, 8) }
        }
    }
}
function Vdf-Get($entries, [string] $k) {
    foreach ($e in $entries) { if ($e.K -ieq $k) { return ,$e.V } }
    return $null
}

# Steam's id for a non-Steam game: CRC-32 of the quoted exe and the name, top
# bit set.  It names the library art files.  Unsigned constants written out:
# PowerShell 5.1 reads 0xEDB88320 and 0x80000000 as negative int32s.
$Crc = $null
$Poly = [uint32]3988292384
$TopBit = [uint32]2147483648
function Crc32([string] $s) {
    if (-not $script:Crc) {
        $script:Crc = New-Object 'uint32[]' 256
        for ($n = 0; $n -lt 256; $n++) {
            $c = [uint32]$n
            for ($k = 0; $k -lt 8; $k++) { if ($c -band 1) { $c = [uint32]($Poly -bxor ($c -shr 1)) } else { $c = [uint32]($c -shr 1) } }
            $script:Crc[$n] = $c
        }
    }
    $c = [uint32]::MaxValue
    foreach ($byte in [System.Text.Encoding]::UTF8.GetBytes($s)) { $c = [uint32]($script:Crc[($c -bxor $byte) -band 0xFF] -bxor ($c -shr 8)) }
    return [uint32]($c -bxor [uint32]::MaxValue)
}
function Shortcut-Id([string] $exeQuoted, [string] $name) { return [uint32]((Crc32 ($exeQuoted + $name)) -bor $TopBit) }

function Steam-Configs {
    $s = Steam-Dir
    if (-not $s) { return @() }
    $u = Join-Path $s 'userdata'
    if (-not (Test-Path -LiteralPath $u)) { return @() }
    return @(Get-ChildItem -LiteralPath $u -Directory | Where-Object { $_.Name -match '^\d+$' -and $_.Name -ne '0' } |
        ForEach-Object { Join-Path $_.FullName 'config' } | Where-Object { Test-Path -LiteralPath $_ })
}
function Steam-Running {
    if ($SteamRoot) { return $false }
    return [bool](Get-Process -Name 'steam' -ErrorAction SilentlyContinue)
}
$SteamWasClosed = $false
function Steam-Close {
    $exe = Join-Path (Steam-Dir) 'steam.exe'
    Log '  Closing Steam...'
    Start-Process -FilePath $exe -ArgumentList '-shutdown'
    for ($n = 0; $n -lt 60 -and (Steam-Running); $n++) { Start-Sleep -Milliseconds 500 }
    if (Steam-Running) { Log '  Steam did not close.'; return $false }
    $script:SteamWasClosed = $true
    return $true
}
function Steam-Reopen {
    if (-not $SteamWasClosed) { return }
    Start-Process -FilePath (Join-Path (Steam-Dir) 'steam.exe')
    Log '  Steam started again.'
}

# The library entry starts the same launcher as the desktop shortcut.
$OnlyFolder = $null		# Uninstall from inside one VR folder: that one alone
function Is-Ours($entry) {
    $name = Vdf-Get $entry.V 'AppName'
    $exe = Vdf-Get $entry.V 'Exe'
    if (-not ($name -eq $Title -and $exe -like ('*\' + $Launcher + '"'))) { return $false }
    if ($OnlyFolder) { return $exe.Trim('"') -ieq (Join-Path $OnlyFolder $Launcher) }
    return $true
}
function Read-Shortcuts([string] $file) {
    if (-not (Test-Path -LiteralPath $file)) {
        $root = New-Object System.Collections.ArrayList
        [void]$root.Add(@{ T = 0; K = 'shortcuts'; V = (New-Object System.Collections.ArrayList) })
        return ,$root
    }
    $b = [System.IO.File]::ReadAllBytes($file)
    $i = 0
    $root = Vdf-ReadMap $b ([ref]$i)
    if (-not ($root | Where-Object { $_.K -ieq 'shortcuts' -and $_.T -eq 0 })) { throw ('no shortcuts list in ' + $file + '; left alone') }
    return ,$root
}
function Write-Shortcuts([string] $file, $root) {
    $ms = New-Object System.IO.MemoryStream
    Vdf-Write $root $ms
    $ms.WriteByte(8)
    $backup = $file + '.before-nolf-vr'
    if ((Test-Path -LiteralPath $file) -and -not (Test-Path -LiteralPath $backup)) { Copy-Item -LiteralPath $file -Destination $backup }
    [System.IO.File]::WriteAllBytes($file, $ms.ToArray())
}
function Renumber($list) { for ($n = 0; $n -lt $list.Count; $n++) { $list[$n].K = [string]$n } }

function New-ShortcutEntry([string] $vr) {
    $exe = '"' + (Join-Path $vr $Launcher) + '"'
    $id = Shortcut-Id $exe $Title
    $v = New-Object System.Collections.ArrayList
    foreach ($f in @(
        @{ T = 2; K = 'appid'; V = [BitConverter]::ToInt32([BitConverter]::GetBytes($id), 0) },
        @{ T = 1; K = 'AppName'; V = $Title },
        @{ T = 1; K = 'Exe'; V = $exe },
        @{ T = 1; K = 'StartDir'; V = ('"' + $vr + '\"') },
        @{ T = 1; K = 'icon'; V = (Join-Path $vr 'game\lithtech.exe') },
        @{ T = 1; K = 'ShortcutPath'; V = '' },
        @{ T = 1; K = 'LaunchOptions'; V = '' },
        @{ T = 2; K = 'IsHidden'; V = 0 },
        @{ T = 2; K = 'AllowDesktopConfig'; V = 1 },
        @{ T = 2; K = 'AllowOverlay'; V = 1 },
        @{ T = 2; K = 'OpenVR'; V = 1 },	# a VR game: listed in SteamVR's library too
        @{ T = 2; K = 'Devkit'; V = 0 },
        @{ T = 1; K = 'DevkitGameID'; V = '' },
        @{ T = 2; K = 'DevkitOverrideAppID'; V = 0 },
        @{ T = 2; K = 'LastPlayTime'; V = 0 },
        @{ T = 1; K = 'FlatpakAppID'; V = '' },
        @{ T = 0; K = 'tags'; V = (New-Object System.Collections.ArrayList) })) { [void]$v.Add($f) }
    return @{ Entry = @{ T = 0; K = '0'; V = $v }; Id = $id }
}
function Steam-Art([string] $config, [uint32] $id, [bool] $add, [string] $vr) {
    $grid = Join-Path $config 'grid'
    $files = @(($id.ToString() + '_hero.png'), ($id.ToString() + '.png'), ($id.ToString() + 'p.png'))
    if ($add) {
        # The box art, as the library's tall cover (the wide ones would crop it).
        $art = Join-Path $vr 'tools\vrsplash.png'
        if (-not (Test-Path -LiteralPath $art)) { return }
        New-Item -ItemType Directory -Force -Path $grid | Out-Null
        Copy-Item -LiteralPath $art -Destination (Join-Path $grid ($id.ToString() + 'p.png')) -Force
    } else {
        foreach ($f in $files) { $p = Join-Path $grid $f; if (Test-Path -LiteralPath $p) { Remove-Item -LiteralPath $p -Force } }
    }
}
function Steam-Add([string] $vr) {
    $configs = Steam-Configs
    if ($configs.Count -eq 0) { return 'no Steam' }
    foreach ($c in $configs) {
        $file = Join-Path $c 'shortcuts.vdf'
        $root = Read-Shortcuts $file
        $list = Vdf-Get $root 'shortcuts'
        foreach ($e in @($list)) { if (Is-Ours $e) { [void]$list.Remove($e) } }
        $new = New-ShortcutEntry $vr
        [void]$list.Add($new.Entry)
        Steam-Art $c $new.Id $true $vr
        Renumber $list
        Write-Shortcuts $file $root
    }
    return 'added'
}
function Steam-HasOurs {
    foreach ($c in Steam-Configs) {
        $file = Join-Path $c 'shortcuts.vdf'
        if (-not (Test-Path -LiteralPath $file)) { continue }
        try { foreach ($e in (Vdf-Get (Read-Shortcuts $file) 'shortcuts')) { if (Is-Ours $e) { return $true } } } catch { }
    }
    return $false
}
function Steam-Remove {
    foreach ($c in Steam-Configs) {
        $file = Join-Path $c 'shortcuts.vdf'
        if (-not (Test-Path -LiteralPath $file)) { continue }
        $root = Read-Shortcuts $file
        $list = Vdf-Get $root 'shortcuts'
        $removed = 0
        foreach ($e in @($list)) {
            if (Is-Ours $e) {
                Steam-Art $c ([uint32][BitConverter]::ToUInt32([BitConverter]::GetBytes([int32](Vdf-Get $e.V 'appid')), 0)) $false ''
                [void]$list.Remove($e); $removed++
            }
        }
        if ($removed) { Renumber $list; Write-Shortcuts $file $root }
    }
}
function Steam-Ready([bool] $quietAllowed) {
    if (-not (Steam-Running)) { return $true }
    if ($NoPrompt) {
        if ($quietAllowed -and $CloseSteam) { return (Steam-Close) }
        return $false
    }
    if (Ask-YesNo 'Steam is open, and it has to be closed for this.  Close Steam now (it opens again after)?') { return (Steam-Close) }
    return $false
}

# --- install ---------------------------------------------------------------------

function Make-Shortcut([string] $lnk, [string] $target, [string] $arguments, [string] $workdir, [string] $icon, [string] $what, [int] $style) {
    $sh = New-Object -ComObject WScript.Shell
    $s = $sh.CreateShortcut($lnk)
    $s.TargetPath = $target
    $s.Arguments = $arguments
    $s.WorkingDirectory = $workdir
    $s.IconLocation = $icon + ',0'
    $s.Description = $what
    $s.WindowStyle = $style
    $s.Save()
}

function Write-Launcher([string] $path, [string] $title, [string] $extra) {
    Set-Content -LiteralPath $path -Value @(
        '@echo off',
        ('rem ' + $title),
        ('rem Made by ' + $ProductFile + ' ' + $Version + ' Setup.  Run Setup.bat again if the game moves.'),
        'rem No parenthesised blocks: a path with "(x86)" in it would end them early.',
        'setlocal',
        ('powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\play-vr.ps1" -Native ' + $extra + ' %*'),
        'if errorlevel 1 pause'
    ) -Encoding ASCII
}

# The font cache the game writes beside itself: a float version, a uint32
# record count, then 1012 bytes per font.  The Modernizer-based client cannot
# build it from nothing (it stops at 8 fonts), the retail game builds all 9.
function Font-Records([string] $path) {
    if (-not (Test-Path -LiteralPath $path)) { return 0 }
    $len = (Get-Item -LiteralPath $path).Length
    if ($len -lt 1020) { return 0 }
    return [int](($len - 8) / 1012)
}
function Seed-Fonts([string] $game) {
    $fd = Join-Path $game 'FontData.fnt'
    $have = Font-Records $fd
    if ($have -ge 9) { Log ('  Font cache: ' + $have + ' records'); return }
    if ($NoFontSeed) { Log ('  Font cache: ' + $have + ' records (-NoFontSeed: not built)'); return }
    if ($have -gt 0) { Remove-Item -LiteralPath $fd -Force }
    $rez = @()
    foreach ($r in @('NOLF.rez', 'NOLF2.rez', 'nolfu003.rez', 'nolfcres003.rez', 'NolfGoty.rez')) { if (Has-File $game $r 0) { $rez += ('-rez ' + $r) } }
    Log '  Font cache: running the original game once to build it (a window flashes up)'
    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName = Join-Path $game 'lithtech.exe'
    $psi.Arguments = '-windowtitle "NOLF - building font cache" ' + ($rez -join ' ') + ' +multiplayer 0 +windowed 1'
    $psi.WorkingDirectory = $game
    $psi.UseShellExecute = $false
    $proc = [System.Diagnostics.Process]::Start($psi)
    for ($i = 0; $i -lt 45; $i++) {
        Start-Sleep -Seconds 1
        if ((Font-Records $fd) -ge 9) { break }
        if ($proc.HasExited) { break }
    }
    if (-not $proc.HasExited) {
        try { $proc.CloseMainWindow() | Out-Null; $proc.WaitForExit(4000) | Out-Null } catch { }
        if (-not $proc.HasExited) { try { $proc.Kill() } catch { } }
    }
    Start-Sleep -Milliseconds 800
    $got = Font-Records $fd
    if ($got -ge 9) { Log ('  Font cache: built, ' + $got + ' records') }
    else { Log ('  Font cache: ' + $got + ' records; the game may not start') 'Yellow' }
}

# The game's own files, copied into VR\game: from the installed game, an
# earlier NOLF VR's game folder (saves and settings come with it), or the two
# discs.  Nothing of ours, and no flat mod that would fight it, is copied in.
$OurGameFiles = @('Modernizer.rez', 'd3dstub.ren', 'DINPUT.dll', 'SDL2.dll', 'vrtune.cfg', 'vrweapons.cfg')
$SkipFiles = $OurGameFiles + @('ditest.exe', 'Play NOLF.bat', 'pick-resolution.ps1', 'READ ME FIRST.txt', 'nolf-stabilizer.log', 'WidescreenGOTY.rez')
$SkipDirs = @('Custom', 'custom', '_original launcher (not used)', 'logs', 'VR', 'gdh')

function Copy-Game([string] $vr) {
    $game = Join-Path $vr 'game'
    New-Item -ItemType Directory -Force -Path $game | Out-Null
    $already = (Has-File $game 'NOLF.rez' 0) -and (Has-File $game 'lithtech.exe' 0)
    # A first install looks for an earlier version's saves by itself. An update
    # already has them here, and so does a reinstall after an uninstall (which
    # keeps the saves and settings): those are the player's newest, and another
    # folder's must never land on top of them.
    $ownSaves = (Test-Path -LiteralPath (Join-Path $game 'Save')) -or (Test-Path -LiteralPath (Join-Path $game 'autoexec.cfg'))
    if (-not $already -and -not $ownSaves -and -not $Sources.ContainsKey('Previous') -and -not $NoPrevious) {
        $auto = Find-Previous
        if ($auto) { $Sources['Previous'] = $auto; Log ('  An earlier No One Lives Forever VR: ' + $auto) }
    }
    $inPlace = $Sources.ContainsKey('Previous') -and ($Sources['Previous'].TrimEnd('\') -ieq $game.TrimEnd('\'))
    if ($inPlace) {
        Log '  The game, your saved games and your settings are already here'
    } elseif ($Sources.ContainsKey('Previous')) {
        $src = $Sources['Previous']
        Log ('  Copying the game, your saved games and your settings from ' + $src)
        # /XO: a newer save or setting already here is never replaced by an older one.
        $rc = @($src, $game, '/E', '/XO', '/NFL', '/NDL', '/NJH', '/NJS', '/NP', '/XF') + $SkipFiles + @('/XD') + ($SkipDirs | ForEach-Object { Combine-Path $src $_ })
        $null = & robocopy @rc
        if ($LASTEXITCODE -ge 8) { throw ('copying the game failed (robocopy ' + $LASTEXITCODE + ')') }
        # An earlier NOLF VR's Game Tome notes, beside its game folder.
        $oldBook = Combine-Path (Split-Path -Parent $src) 'GameTome'
        foreach ($n in @('ink.txt', 'place.txt')) {
            $from = Combine-Path $oldBook $n
            $to = Join-Path $vr ('GameTome\' + $n)
            if ((Test-Path -LiteralPath $from) -and -not (Test-Path -LiteralPath $to)) {
                New-Item -ItemType Directory -Force -Path (Join-Path $vr 'GameTome') | Out-Null
                Copy-Item -LiteralPath $from -Destination $to -Force
                Log ('  Your Game Tome notes (' + $n + ') brought over')
            }
        }
    } elseif ($already) {
        Log '  The game is already copied; checking it'
    } elseif ($Sources.ContainsKey('Install')) {
        $src = $Sources['Install']
        Log ('  Copying the game from ' + $src + ' (a minute; your original is not changed)')
        # Saves and settings kept here from an earlier install (an uninstall
        # leaves them) are never replaced by the original game's own.
        $xf = @($SkipFiles); $xd = @($SkipDirs | ForEach-Object { Combine-Path $src $_ })
        if (Test-Path -LiteralPath (Join-Path $game 'autoexec.cfg')) { $xf += 'autoexec.cfg' }
        if (Test-Path -LiteralPath (Join-Path $game 'Save')) { $xd += (Combine-Path $src 'Save'); Log '  Your saved games here are kept' }
        $rc = @($src, $game, '/E', '/NFL', '/NDL', '/NJH', '/NJS', '/NP', '/XF') + $xf + @('/XD') + $xd
        $null = & robocopy @rc
        if ($LASTEXITCODE -ge 8) { throw ('copying the game failed (robocopy ' + $LASTEXITCODE + ')') }
    } elseif ($Sources.ContainsKey('Disc1') -and $Sources.ContainsKey('Disc2')) {
        Log '  Building the game from your discs'
        $d1 = $Sources['Disc1']; $d2 = $Sources['Disc2']
        $n = 0
        foreach ($pair in @(@((Combine-Path $d2 'Game'), $game, '*'), @((Combine-Path $d2 'Movies'), (Join-Path $game 'Movies'), '*'),
                            @((Combine-Path $d2 'Data'), $game, '*.rez'), @((Combine-Path $d1 'Data'), $game, '*.rez'))) {
            if (-not (Test-Path -LiteralPath $pair[0])) { continue }
            New-Item -ItemType Directory -Force -Path $pair[1] | Out-Null
            foreach ($f in @(Get-ChildItem -LiteralPath $pair[0] -File -Filter $pair[2])) {
                if ($OurGameFiles -contains $f.Name) { continue }
                Copy-Item -LiteralPath $f.FullName -Destination (Join-Path $pair[1] $f.Name) -Force
                $n++
            }
        }
        if ($n -eq 0) { throw 'nothing was copied from the discs; are they the NOLF Game of the Year discs?' }
        if (-not (Has-File $game 'NOLF.REZ' $ID_NOLF_REZ)) { throw 'NOLF.REZ did not arrive from disc 2, or is the wrong size' }
        if (-not (Has-File $game 'NOLF2.REZ' $ID_NOLF2_REZ)) { throw 'NOLF2.REZ did not arrive from disc 1, or is the wrong size' }
        Log ('  ' + $n + ' files copied from the discs and checked')
    }
    Unmount-All
    # Files from a disc keep the read-only attribute, and the game then cannot
    # write its settings, its font cache or your saves.
    foreach ($f in @(Get-ChildItem -LiteralPath $game -Recurse -File)) { if ($f.IsReadOnly) { $f.IsReadOnly = $false } }
    New-Item -ItemType Directory -Force -Path (Join-Path $game 'custom') | Out-Null
    if (-not (Has-File $game 'NOLFGOTY.REZ' 0) -or -not (Has-File $game 'nolfu003.rez' 0)) {
        throw 'this is not the Game of the Year edition (v1.004): NOLFGOTY.REZ or nolfu003.rez is missing'
    }
    if (-not (Has-File $game 'lithtech.exe' 0)) { throw 'lithtech.exe is missing from the game' }
    Log '  Game of the Year edition found'
}

function Is-Kept([string] $rel) {
    foreach ($k in $Keep) { if ($rel -ieq $k -or $rel.StartsWith($k + '\', [StringComparison]::OrdinalIgnoreCase)) { return $true } }
    return $false
}

function Install-Here {
    $vr = $InstallTo
    # AN EARLIER VERSION IS UPDATED WHERE IT IS. 1.2 and before ran from the
    # folder the zip was unpacked into, with the same layout a VR folder has
    # (game, host, tools, GameTome). When the player points Setup at it, or no
    # installed game is found to put a VR folder in, that folder becomes the
    # VR folder: nothing is copied to another drive (a player's report: it
    # copied his whole install from X: to C: instead).
    if (-not $vr -and $Sources.ContainsKey('Previous') -and ($PreviousGiven -or -not $Sources.ContainsKey('Install'))) {
        $oldRoot = Split-Path -Parent $Sources['Previous']
        if ((Test-Path -LiteralPath (Combine-Path $oldRoot 'tools\play-vr.ps1')) -and (Can-Write $oldRoot)) {
            $vr = $oldRoot
            Log ('  Updating your earlier No One Lives Forever VR where it is: ' + $vr)
            # Its launchers are this version's now; the old ones are 1.2's own files.
            foreach ($old in @('Setup.bat', 'Play No One Lives Forever VR.bat', 'Collect report.bat', 'tools\collect-report.ps1')) {
                $p = Combine-Path $vr $old
                if (Test-Path -LiteralPath $p) { Remove-Item -LiteralPath $p -Force; Log ('  Removed the old ' + $old) }
            }
        }
    }
    if (-not $vr) { $vr = VR-Home }
    if (-not $vr -or -not (Can-Write $vr)) {
        $fb = Fallback-Home
        if ($vr) { Log ('  The game folder cannot be written to; the VR folder goes in ' + $fb) }
        $vr = $fb
        if (-not (Can-Write $vr)) { throw ('cannot write to ' + $vr) }
    }
    $note = Join-Path $vr 'Your saves are kept here.txt'
    if (Test-Path -LiteralPath $note) { Remove-Item -LiteralPath $note -Force }

    Copy-Game $vr

    # Our files: replaced on every run (an update).
    $manifest = New-Object System.Collections.Generic.List[string]
    foreach ($top in @('game', 'host', 'tools', 'GameTome')) {
        $src = Join-Path $Package $top
        if (-not (Test-Path -LiteralPath $src)) { continue }
        foreach ($f in @(Get-ChildItem -LiteralPath $src -Recurse -File)) {
            $rel = $top + '\' + $f.FullName.Substring($src.Length + 1)
            if (Is-Kept $rel) { continue }
            $dst = Join-Path $vr $rel
            New-Item -ItemType Directory -Force -Path (Split-Path -Parent $dst) | Out-Null
            Copy-Item -LiteralPath $f.FullName -Destination $dst -Force
            $manifest.Add($rel)
        }
    }
    Copy-Item -LiteralPath (Join-Path $Here 'setup.ps1') -Destination (Join-Path $vr 'tools\setup.ps1') -Force
    if (-not $manifest.Contains('tools\setup.ps1')) { $manifest.Add('tools\setup.ps1') }
    foreach ($k in @('Uninstall.bat', 'Collect logs.bat', 'README.md', 'THIRD-PARTY-NOTICES.md')) {
        $src = Join-Path $Here $k
        if (-not (Test-Path -LiteralPath $src)) { $src = Join-Path (Split-Path -Parent $Here) $k }
        if (Test-Path -LiteralPath $src) { Copy-Item -LiteralPath $src -Destination (Join-Path $vr $k) -Force; $manifest.Add($k) }
    }
    Write-Launcher (Join-Path $vr $Launcher) ($GameName + ' in VR.') ''
    Write-Launcher (Join-Path $vr $FlatLauncher) ($GameName + ' on the monitor, as the original.') '-Flat'
    $manifest.Add($Launcher); $manifest.Add($FlatLauncher)
    Set-Content -LiteralPath (Join-Path $vr 'version.txt') -Value ($Product + ' ' + $Version) -Encoding ASCII
    $manifest.Add('version.txt')

    $game = Join-Path $vr 'game'
    Seed-Fonts $game
    # The game reads an absent setting as zero, and an install whose Options were
    # never visited has none (gore, water animation and the sky all off): the
    # retail values are written where nothing is set.  Never changes a setting.
    $repair = Join-Path $vr 'tools\repair-settings.ps1'
    $cfg = Join-Path $game 'autoexec.cfg'
    if ((Test-Path -LiteralPath $repair) -and (Test-Path -LiteralPath $cfg)) {
        & powershell -NoProfile -ExecutionPolicy Bypass -File $repair -Config $cfg | Out-Null
        Log '  Game settings checked'
    }
    # Cate's gloves for her VR hands, from her outfits in the game's own files.
    $gdhExe = Join-Path $vr 'tools\gdh_setup.exe'
    $gdhDir = Join-Path $game 'gdh'
    if ((Test-Path -LiteralPath $gdhExe) -and (Test-Path -LiteralPath (Join-Path $gdhDir 'cate_hand_r.gdh'))) {
        # Its error lines arrive as PowerShell errors through 2>&1, and under
        # 'Stop' the first one would end Setup; a failure here only means the
        # painted glove, so they are collected as text instead.
        $prevEap = $ErrorActionPreference
        $ErrorActionPreference = 'Continue'
        $out = & $gdhExe nolf --game $game --hands $gdhDir --out $gdhDir 2>&1
        $gdhCode = $LASTEXITCODE
        $ErrorActionPreference = $prevEap
        foreach ($l in $out) { Add-Content -LiteralPath $LogFile -Value ('    ' + [string]$l) -Encoding UTF8 }
        $made = @(Get-ChildItem -LiteralPath $gdhDir -Filter 'cate_glove_*.tga' -ErrorAction SilentlyContinue)
        if ($gdhCode -eq 0) { Log ('  Cate''s gloves made from your game (' + $made.Count + ' outfits)') }
        else { Log '  Cate''s gloves could not be made; her hands wear the painted glove' }
        foreach ($m in $made) { $manifest.Add('game\gdh\' + $m.Name) }
    }

    # Everything copied from the game is listed too, so Uninstall takes it all
    # away, except what is the player's own (saves, settings, notes).
    foreach ($f in @(Get-ChildItem -LiteralPath $game -Recurse -File)) {
        $rel = 'game\' + $f.FullName.Substring($game.Length + 1)
        if (Is-Kept $rel) { continue }
        if ($rel -like 'game\logs\*') { continue }
        if (-not $manifest.Contains($rel)) { $manifest.Add($rel) }
    }

    if (-not $NoShortcuts) {
        $lnk = Join-Path (Desktop) $ShortcutName
        # The launcher's window starts minimized (7): out of the way, and still
        # there to read if the game cannot start.
        Make-Shortcut $lnk (Join-Path $vr $Launcher) '' $vr (Join-Path $game 'lithtech.exe') ($GameName + ' in VR') 7
        Log ('  Desktop shortcut: ' + $ShortcutName)
    }

    $manifest.Add('install-manifest.txt')
    Set-Content -LiteralPath (Join-Path $vr 'install-manifest.txt') -Value (@(
        ('# ' + $Product + ' ' + $Version + ', installed ' + (Get-Date -Format 'yyyy-MM-dd HH:mm')),
        ('# game: ' + $(if ($Sources.ContainsKey('Install')) { $Sources['Install'] } elseif ($Sources.ContainsKey('Previous')) { $Sources['Previous'] } else { 'the discs' })),
        '# Uninstall removes exactly these files.  Saved games, settings and Game Tome notes are not in it.') + $manifest) -Encoding UTF8
    Remember-VRFolder $vr $true
    return $vr
}

function Do-Install {
    Banner 'Setup'
    if (-not $Package) { throw 'Run Setup.bat from the folder you unzipped (it holds files\game\Modernizer.rez).' }
    Search-Game
    if (-not (Have-Enough) -and -not $InstallTo) {
        # An earlier install of this version may already hold the game.
        foreach ($v in Installed-VRFolders) { if ((Has-File (Join-Path $v 'game') 'NOLF.rez' 0)) { $script:InstallTo = $v; break } }
    }
    if (-not (Have-Enough) -and -not $InstallTo -and -not $NoPrevious) {
        # No game found, but an earlier version's folder holds a whole copy.
        $auto = Find-Previous
        if ($auto) { $Sources['Previous'] = $auto; Log ('  An earlier No One Lives Forever VR: ' + $auto) }
    }
    if (-not (Have-Enough) -and -not $InstallTo) { Ask-Source }
    if (-not (Have-Enough) -and -not ($InstallTo -and (Has-File (Join-Path $InstallTo 'game') 'NOLF.rez' 0))) {
        Log ''
        Log 'No One Lives Forever was not found, so nothing was installed.'
        Log 'Install the Game of the Year edition (or have both discs), then run Setup.bat again,'
        Log 'or drag your game folder or both disc images onto Setup.bat.'
        $Result['result'] = 'no game found'
        Finish 1
    }
    $vr = Install-Here
    Log ''
    Log ('Installed to ' + $vr) 'Green'
    $Result['vrFolder'] = $vr

    $Result['steam'] = 'skipped'
    if (-not $NoSteam -and (Steam-Configs).Count -gt 0) {
        $want = $false
        if ($NoPrompt) { $want = [bool]$AddToSteam }
        else { Say ''; $want = Ask-YesNo ('Add ' + $Title + ' to your Steam library?') }
        if ($want) {
            if (Steam-Ready $true) {
                $Result['steam'] = Steam-Add $vr
                Log 'Added to your Steam library (and SteamVR''s).'
                Steam-Reopen
            } else {
                $Result['steam'] = 'skipped: Steam is open'
                Log 'Not added to Steam: Steam has to be closed.  Run Setup.bat again any time to add it.'
            }
        } else {
            Log 'Not added to your Steam library (run Setup.bat again any time to add it).'
        }
    } elseif (-not $NoSteam) {
        Log 'Steam was not found on this PC, so there is no Steam library entry.'
    }
    Log ''
    Log 'Done.  Put your headset on (Virtual Desktop, SteamVR or Link running), then start'
    Log 'the game from the desktop shortcut, or "No One Lives Forever VR.cmd" in the VR folder.'
    Log 'Uninstall.bat and Collect logs.bat are in the VR folder too.'
    Copy-Item -LiteralPath $LogFile -Destination (Join-Path $vr 'setup-log.txt') -Force
    Add-Content -LiteralPath (Join-Path $vr 'install-manifest.txt') -Value 'setup-log.txt' -Encoding UTF8
    $Result['result'] = 'installed'
    if (-not $NoPrompt) { try { Start-Process explorer.exe -ArgumentList ('"' + $vr + '"') } catch { } }
}

# --- uninstall -------------------------------------------------------------------

function Remove-Empty([string] $dir) {
    if (-not (Test-Path -LiteralPath $dir)) { return }
    foreach ($d in Get-ChildItem -LiteralPath $dir -Directory -Recurse | Sort-Object { $_.FullName.Length } -Descending) {
        if (-not (Get-ChildItem -LiteralPath $d.FullName -Force)) { Remove-Item -LiteralPath $d.FullName -Force }
    }
    if (-not (Get-ChildItem -LiteralPath $dir -Force)) { Remove-Item -LiteralPath $dir -Force }
}

function Do-Uninstall {
    Banner 'Uninstall'
    Search-Game
    $folders = Installed-VRFolders
    # Run from a VR folder's own tools (its Uninstall.bat): that install alone.
    # A player with two (an old folder updated where it was, and a copy made
    # elsewhere before that) keeps the other.
    if ((Split-Path -Leaf $Here) -ieq 'tools' -and (Test-Path -LiteralPath (Join-Path (Split-Path -Parent $Here) 'install-manifest.txt'))) {
        $script:OnlyFolder = Split-Path -Parent $Here
        $folders = @($OnlyFolder)
    }
    $Result['steam'] = 'none'
    if (Steam-HasOurs) {
        if (Steam-Ready $true) {
            Steam-Remove
            $Result['steam'] = 'removed'
            Log 'Removed from your Steam library.'
            Steam-Reopen
        } else {
            $Result['steam'] = 'left: Steam is open'
            Log 'Still in your Steam library: Steam has to be closed.  Close it and run Uninstall again to remove it.'
        }
    }
    if ($folders.Count -eq 0) { Log 'Nothing else to uninstall: no VR folder was found.'; $Result['result'] = 'nothing installed'; return }
    foreach ($vr in $folders) {
        Log ('Removing ' + $vr)
        Remember-VRFolder $vr $false
        $listed = Get-Content -LiteralPath (Join-Path $vr 'install-manifest.txt') | Where-Object { $_ -and -not $_.StartsWith('#') }
        foreach ($rel in $listed) {
            if (Is-Kept $rel) { continue }
            $p = Join-Path $vr $rel
            if (Test-Path -LiteralPath $p) { Remove-Item -LiteralPath $p -Force }
        }
        # What the game and the host wrote that is not the player's: logs, the
        # headset's eye size, crash notes.
        foreach ($d in @('game\logs', 'logs')) { $p = Join-Path $vr $d; if (Test-Path -LiteralPath $p) { Remove-Item -LiteralPath $p -Recurse -Force } }
        foreach ($f in @('headset-eye.txt', 'flat-fallback.txt', 'host\GameTome\GameTomeLayer_log.txt', 'host\features\GameOrDieFeatures_log.txt', 'game\Debug.log', 'game\crash.txt', 'game\FontData.fnt')) {
            $p = Join-Path $vr $f; if (Test-Path -LiteralPath $p) { Remove-Item -LiteralPath $p -Force }
        }
        Remove-Empty $vr
        if (Test-Path -LiteralPath $vr) {
            Set-Content -LiteralPath (Join-Path $vr 'Your saves are kept here.txt') -Value @(
                ($Product + ' was uninstalled.  Your saved games, settings and Game Tome'),
                'notes are kept here, and come back if you install it again.',
                'Delete this VR folder to remove them too.') -Encoding ASCII
            Log '  Your saved games and settings are kept there.'
        } else {
            Log '  Removed.'
        }
    }
    $lnk = Join-Path (Desktop) $ShortcutName
    if (Test-Path -LiteralPath $lnk) {
        $target = ''
        try { $target = (New-Object -ComObject WScript.Shell).CreateShortcut($lnk).TargetPath } catch { }
        $mine = $true
        if ($target) { $mine = @($folders | Where-Object { $target -ieq (Join-Path $_ $Launcher) }).Count -gt 0 }
        if ($mine) { Remove-Item -LiteralPath $lnk -Force; Log ('Removed the desktop shortcut ' + $ShortcutName) }
        else { Log ('The desktop shortcut starts another install (' + $target + '), so it stays.') }
    }
    Log ''
    Log ($Product + ' is uninstalled.  The game itself is untouched.')
    $Result['result'] = 'uninstalled'
}

# --- collect logs ------------------------------------------------------------------

function Do-Collect {
    Banner 'Collect logs'
    Search-Game
    $stamp = Get-Date -Format 'yyyyMMdd-HHmm'
    $work = Join-Path ([System.IO.Path]::GetTempPath()) ('nolf-vr-logs-' + $stamp)
    if (Test-Path -LiteralPath $work) { Remove-Item -LiteralPath $work -Recurse -Force }
    New-Item -ItemType Directory -Path $work | Out-Null
    # Each file read with every kind of sharing allowed, so a log the game or
    # the headset host is still writing comes along too (Copy-Item refuses a
    # file that is open for writing, and one such file used to stop the whole
    # collection: a player's report with the game still running had no logs).
    # A file that still cannot be read is named in skipped.txt; nothing stops.
    $copyShared = {
        param([string] $src, [string] $dst)
        try {
            New-Item -ItemType Directory -Force -Path (Split-Path -Parent $dst) | Out-Null
            $in = New-Object System.IO.FileStream($src, [System.IO.FileMode]::Open, [System.IO.FileAccess]::Read,
                ([System.IO.FileShare]::ReadWrite -bor [System.IO.FileShare]::Delete))
            try {
                $out = [System.IO.File]::Create($dst)
                try { $in.CopyTo($out) } finally { $out.Dispose() }
            } finally { $in.Dispose() }
        } catch {
            Add-Content -LiteralPath (Join-Path $work 'skipped.txt') -Value ($src + ': ' + $_.Exception.Message) -Encoding UTF8
        }
    }
    $take = {
        param([string] $from, [string] $as)
        if (-not (Test-Path -LiteralPath $from)) { return }
        $dst = Join-Path $work $as
        $item = Get-Item -LiteralPath $from -Force
        if ($item.PSIsContainer) {
            $base = $item.FullName.TrimEnd('\')
            foreach ($f in Get-ChildItem -LiteralPath $base -Recurse -File -Force) {
                & $copyShared $f.FullName (Join-Path $dst $f.FullName.Substring($base.Length + 1))
            }
        } else {
            & $copyShared $item.FullName $dst
        }
    }
    $folders = Installed-VRFolders
    $n = 0
    foreach ($vr in $folders) {
        $tag = 'vr' + $(if ($n) { $n } else { '' }); $n++
        foreach ($f in @('install-manifest.txt', 'setup-log.txt', 'version.txt')) { & $take (Join-Path $vr $f) ($tag + '\' + $f) }
        # The newest four sessions of each side: the headset's and the game's.
        $hl = Join-Path $vr 'logs'
        if (Test-Path -LiteralPath $hl) {
            Get-ChildItem -LiteralPath $hl -Directory -Filter 'vrhost-*' | Sort-Object LastWriteTime -Descending | Select-Object -First 4 |
                ForEach-Object { & $take $_.FullName ($tag + '\host\' + $_.Name) }
        }
        $gl = Join-Path $vr 'game\logs'
        if (Test-Path -LiteralPath $gl) {
            Get-ChildItem -LiteralPath $gl -Directory | Sort-Object LastWriteTime -Descending | Select-Object -First 4 |
                ForEach-Object { & $take $_.FullName ($tag + '\game\' + $_.Name) }
            Get-ChildItem -LiteralPath $gl -File -Filter 'renstub*.log' | Sort-Object LastWriteTime -Descending | Select-Object -First 2 |
                ForEach-Object { & $take $_.FullName ($tag + '\game\' + $_.Name) }
        }
        foreach ($f in @('game\autoexec.cfg', 'game\crash.txt', 'host\GameTome\GameTomeLayer_log.txt', 'host\features\GameOrDieFeatures_log.txt', 'game\nolf-calibration.txt', 'flat-fallback.txt')) { & $take (Join-Path $vr $f) ($tag + '\' + $f) }
        Log ('Logs from ' + $vr)
    }
    foreach ($m in @('install', 'uninstall')) {
        $p = Join-Path ([System.IO.Path]::GetTempPath()) ('nolf-vr-' + $m + '.txt')
        if (Test-Path -LiteralPath $p) { & $copyShared $p (Join-Path $work (Split-Path -Leaf $p)) }
    }
    if ($Package -and (Test-Path -LiteralPath (Join-Path $Here 'setup-log.txt'))) { Copy-Item -LiteralPath (Join-Path $Here 'setup-log.txt') -Destination $work }

    # This PC: what a diagnosis needs, nothing more.
    $pc = @(($Product + ' ' + $Version + ', this PC, ' + (Get-Date -Format 'yyyy-MM-dd HH:mm')), '')
    try { $os = Get-CimInstance Win32_OperatingSystem; $pc += ('Windows: ' + $os.Caption + ' ' + $os.Version) } catch { }
    try { foreach ($v in Get-CimInstance Win32_VideoController) { $pc += ('Graphics: ' + $v.Name + ', driver ' + $v.DriverVersion) } } catch { }
    foreach ($k in @('HKLM:\SOFTWARE\Khronos\OpenXR\1', 'HKCU:\SOFTWARE\Khronos\OpenXR\1')) {
        try { $v = Get-ItemProperty -LiteralPath $k -ErrorAction Stop; if ($v.ActiveRuntime) { $pc += ('OpenXR runtime (' + $k + '): ' + $v.ActiveRuntime) } } catch { }
    }
    foreach ($nm in @('VirtualDesktop.Streamer', 'vrserver', 'vrcompositor', 'OVRServer_x64')) {
        if (Get-Process -Name $nm -ErrorAction SilentlyContinue) { $pc += ('Running: ' + $nm) }
    }
    $pc += ''
    $pc += ('VR folders found: ' + $folders.Count)
    foreach ($vr in $folders) { $pc += ('  ' + $vr) }
    $pc += ('In the Steam library: ' + (Steam-HasOurs))
    Set-Content -LiteralPath (Join-Path $work 'this-pc.txt') -Value $pc -Encoding UTF8

    $zip = Join-Path (Desktop) ('No-One-Lives-Forever-VR-logs-' + $stamp + '.zip')
    if (Test-Path -LiteralPath $zip) { Remove-Item -LiteralPath $zip -Force }
    Compress-Archive -Path (Join-Path $work '*') -DestinationPath $zip
    Remove-Item -LiteralPath $work -Recurse -Force
    Log ''
    Log ('Made ' + $zip)
    Log 'Send that file to us (Discord or a GitHub issue) with a line on what happened.'
    $Result['zip'] = $zip
    if (-not $NoPrompt) { try { Start-Process explorer.exe -ArgumentList ('/select,"' + $zip + '"') } catch { } }
}

# --- status, for -Detect and -Json -------------------------------------------------

function Game-Status {
    Search-Game
    $installed = @(Installed-VRFolders)
    $vr = $(if ($installed.Count) { $installed[0] } else { $null })
    $ver = $null
    if ($vr -and (Test-Path -LiteralPath (Join-Path $vr 'version.txt'))) { $ver = [string](Get-Content -LiteralPath (Join-Path $vr 'version.txt') -TotalCount 1) }
    $gameFolder = $(if ($Sources.ContainsKey('Install')) { $Sources['Install'] } else { $null })
    [pscustomobject][ordered]@{
        key = 'nolf'; name = $GameName; title = $Title
        found = [bool]$gameFolder -or $Sources.ContainsKey('Previous') -or ($Sources.ContainsKey('Disc1') -and $Sources.ContainsKey('Disc2'))
        gameFolder = $gameFolder
        installed = [bool]$vr
        vrFolder = $vr
        installedVersion = $ver
        launcher = $(if ($vr) { Join-Path $vr $Launcher } else { $null })
        flatLauncher = $(if ($vr) { Join-Path $vr $FlatLauncher } else { $null })
    }
}

function Do-Detect {
    Banner 'Find the game'
    Search-Game
    foreach ($s in Game-Status) {
        if ($s.found) { Log ($s.name + ': ' + $(if ($s.gameFolder) { $s.gameFolder } else { 'discs or an earlier install' }) + $(if ($s.installed) { ', installed ' + $s.installedVersion + ' in ' + $s.vrFolder } else { ', not installed' })) }
        else { Log ($s.name + ': not found' + $(if ($s.installed) { '; installed ' + $s.installedVersion + ' in ' + $s.vrFolder } else { '' })) }
    }
    $Result['steamLibrary'] = Steam-HasOurs
}

switch ($Mode) {
    'detect'    { Do-Detect }
    'install'   { Do-Install }
    'uninstall' { Do-Uninstall }
    'collect'   { Do-Collect }
}
Finish 0
