# ---------------------------------------------------------------------------
# make-release.ps1 - build the archive somebody else can actually install.
#
# The whole risk of shipping a game mod sits in two places: what ends up in the
# archive, and whether the thing tested is the thing shipped. This addresses
# both and refuses to finish if it cannot.
#
# WHAT MAY SHIP IS AN ALLOW-LIST, not a list of things to exclude. A block-list
# is only as good as the last time somebody remembered to extend it; an
# allow-list fails closed on anything new. NOLF's own data - the .rez archives,
# the levels, the art, the sound - is never ours to give away, and the staging
# folder this project develops in is full of it.
#
#   .\tools\make-release.ps1                 -> dist\No-One-Lives-Forever-VR-<date>.zip
#   .\tools\make-release.ps1 -Version 0.2
# ---------------------------------------------------------------------------
param(
    [string]$Version = '',
    [string]$OutDir  = 'dist',
    [switch]$SkipBuild,
    # Package anyway with the debug tools compiled in. For a build going to
    # one tester who needs the switches, never for a public release.
    [switch]$AllowDebugTools
)

$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot -Parent
$Game = Join-Path $Root 'game'

if (-not $Version) { $Version = (Get-Date -Format 'yyyy-MM-dd') }
# The platform goes on the FILE (one repo per game, every platform inside it):
# No-One-Lives-Forever-VR-1.1-PCVR.zip, and later a Quest build beside it.
$Name = "No-One-Lives-Forever-VR-$Version-PCVR"

# A HALF-FINISHED INSTALL IS WORSE THAN A STALE ONE. The build writes into
# game\, and a running game holds a lock on part of it.
$running = Get-Process lithtech -ErrorAction SilentlyContinue
if ($running) {
    throw "lithtech.exe is running (pid $($running.Id)). Close the game first - nothing was built."
}

# ---- THE DEBUG TOOLS MUST BE COMPILED OUT --------------------------------
#
# VR_DEBUG_TOOLS gates a set of switches that are cheats in a player's hands -
# VRDebugGod, VRDebugClip, VRDebugNoAI, VRDebugArsenal - plus the desk
# instruments that end cinematics and hold the trigger. They are all off by
# default, and "off by default" is exactly the guarantee that has failed this
# project before: a setting the program persists is never at its default on
# the machine that has been testing it.
#
# Checked against the SOURCE rather than the binary, which is a proxy and is
# stated as one: it establishes what the next build will contain, and since
# the build above is not skipped by default, what this archive contains.
$vrdt = Join-Path $Root 'src\nolf1-modernizer\NOLF\ClientShellDLL\GameClientShell.cpp'
if (Test-Path -LiteralPath $vrdt) {
    $line = Select-String -LiteralPath $vrdt -Pattern '^#define\s+VR_DEBUG_TOOLS\s+(\d+)' | Select-Object -First 1
    if ($line -and $line.Matches[0].Groups[1].Value -ne '0') {
        if ($AllowDebugTools) {
            Write-Host ''
            Write-Host 'WARNING: VR_DEBUG_TOOLS is 1 - this archive carries the debug' -ForegroundColor Yellow
            Write-Host 'switches and the cheats. -AllowDebugTools was given, so continuing.' -ForegroundColor Yellow
            Write-Host ''
        } else {
            throw ("REFUSING TO PACKAGE: VR_DEBUG_TOOLS is " +
                   $line.Matches[0].Groups[1].Value + " in GameClientShell.cpp, so this " +
                   "build would ship the debug switches and the cheats. Set it to 0 and " +
                   "rebuild, or pass -AllowDebugTools for a tester-only build. Nothing was written.")
        }
    }
}

# ---- NO DASHES IN THE PUBLIC RELEASE TEXT --------------------------------
#
# The player's rule (27 Sep 2026): no em dash, no en dash, and no " - " or
# " -- " standing in for one, in release notes or the Discord post - it reads
# as machine-written and people stop reading. The first line keeps its own
# format ("... v1.1 - Bits & Bobs"). Checked here so it cannot ship by
# accident: docs\release-<version>-notes.md and -discord.md, when present.
foreach ($kind in @('notes', 'discord')) {
    $txt = Join-Path $Root ("docs\release-{0}-{1}.md" -f $Version, $kind)
    if (-not (Test-Path -LiteralPath $txt)) { continue }
    $dashLines = @()
    $n = 0
    foreach ($line in [IO.File]::ReadAllLines($txt, [Text.Encoding]::UTF8)) {
        $n++
        if ($n -eq 1) { continue }
        if ($line.IndexOf([char]0x2014) -ge 0 -or $line.IndexOf([char]0x2013) -ge 0 -or
            $line -match '\S -{1,2} \S') { $dashLines += ("  line {0}: {1}" -f $n, $line.Trim()) }
    }
    if ($dashLines.Count) {
        throw ("REFUSING TO PACKAGE: dashes in {0} (rewrite the sentence - a comma, colon or full stop):`n{1}" -f $txt, ($dashLines -join "`n"))
    }
    Write-Host ("public text checked, no dashes: {0}" -f (Split-Path $txt -Leaf)) -ForegroundColor Green
}

if (-not $SkipBuild) {
    Write-Host '=== building the client and the renderer ===' -ForegroundColor Cyan
    & powershell -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'build.ps1') | Select-Object -Last 2
    if ($LASTEXITCODE) { throw "the client build failed (exit $LASTEXITCODE) - nothing was packaged." }
    & powershell -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'build-renstub.ps1') | Select-Object -Last 2
    if ($LASTEXITCODE) { throw "the renderer build failed (exit $LASTEXITCODE) - nothing was packaged." }
}

# ---- THE ALLOW-LIST ------------------------------------------------------
#
# source (relative to the repo) -> where it goes in the archive.
# Everything else is refused, by construction: nothing is copied that is not
# named here.
$Ship = @(
    @{ from = 'game\Modernizer.rez';    to = 'game\Modernizer.rez';     what = 'the VR game client, packed' },
    @{ from = 'game\d3dstub.ren';       to = 'game\d3dstub.ren';        what = 'the D3D11 renderer' },
    @{ from = 'host\nolfvr.exe';        to = 'host\nolfvr.exe';         what = 'the OpenXR host' },
    @{ from = 'host\openxr_loader.dll'; to = 'host\openxr_loader.dll';  what = 'the OpenXR loader' },
    @{ from = 'config\vrtune.cfg';     to = 'game\vrtune.cfg';         what = 'the tuned muzzle points, every gun, tuned in headset testing' },
    @{ from = 'config\vrweapons.cfg';   to = 'game\vrweapons.cfg';       what = 'per-weapon view-model scale overrides' },
    # Cate's hands (Game Or Die Hands): our hand model reshaped into a woman's hand, and our own
    # painted glove. Ours: built from a CC0 base (see THIRD-PARTY-NOTICES.md). Her outfits' own
    # gloves are made from the game's files and never ship.
    @{ from = 'art\gdh\cate_hand_l.gdh'; to = 'game\gdh\cate_hand_l.gdh'; what = 'Cate''s left hand: mesh, skeleton, finger poses' },
    @{ from = 'art\gdh\cate_hand_r.gdh'; to = 'game\gdh\cate_hand_r.gdh'; what = 'Cate''s right hand' },
    @{ from = 'art\gdh\nolf_grips.txt'; to = 'game\gdh\nolf_grips.txt'; what = 'her grip on each gun and the flashlight, shaped in the Hold Editor' },
    @{ from = 'art\gdh\cate_glove.tga';  to = 'game\gdh\cate_glove.tga';  what = 'our painted glove for her hands' },
    @{ from = 'art\gdh\glove_detail.tga'; to = 'game\gdh\glove_detail.tga'; what = 'the glove''s creases, laid over her outfits'' gloves at setup (from the CC0 base, ours)' },
    @{ from = 'art\gdh\holgear_rig.gdm'; to = 'game\gdh\holgear_rig.gdm'; what = 'the shoulder rig''s holster and magazine pouch (Game Or Die Features, ours)' },
    @{ from = 'art\gdh\holgear_rig.tga'; to = 'game\gdh\holgear_rig.tga'; what = 'the shoulder rig''s tan leather, its light baked in' },
    @{ from = 'host\gdh_setup.exe';      to = 'tools\gdh_setup.exe';      what = 'makes her outfits'' own gloves at setup, from the player''s own game files (Game Or Die Hands, ours)' },
    @{ from = 'tools\crashtools\stackdump32.exe'; to = 'tools\crashtools\stackdump32.exe'; what = 'the freeze snapshot: when the game stops answering for 3 s, the VR host has it write where every thread is stuck into the log folder (ours)' },
    @{ from = 'game\SDL2.dll';         to = 'game\SDL2.dll';           what = 'SDL2 - the client DLL imports it and retail has none' },
    @{ from = 'game\DINPUT.dll';       to = 'game\DINPUT.dll';         what = 'the keyboard proxy - chat and console keys in VR' },
    @{ from = 'tools\play-vr.ps1';      to = 'tools\play-vr.ps1';       what = 'the launcher' },
    @{ from = 'tools\run.ps1';          to = 'tools\run.ps1';           what = 'the launcher''s second half - play-vr.ps1 calls it; the 21 Sep install test shipped without it and could not launch' },
    @{ from = 'tools\repair-settings.ps1'; to = 'tools\repair-settings.ps1'; what = 'the settings repair' },
    @{ from = 'tools\setup.ps1';        to = 'setup.ps1';              what = 'Setup: finds the game (folder, discs, zip), makes <game>\VR; also Uninstall and Collect logs' }
    # (docs\MOTION-CONTROLS.md no longer ships: it is a development note from
    # before most of the controls existed, and the README carries the controls.)
)

# THE FILES A USER DOUBLE-CLICKS. Written here rather than kept in the tree, so
# the archive can never carry a stale copy of them. -ExecutionPolicy Bypass
# applies to that one run and changes no system setting. %* carries whatever
# was dragged onto Setup.bat (a game folder, both disc images, a zip) and the
# switches a hub passes (-Quiet, -Json, -GamePath). No parenthesised blocks: a
# path with "(x86)" in it would end them early.
$SetupBat = @'
@echo off
rem No One Lives Forever VR Setup.  Finds your copy of No One Lives Forever
rem (an installed folder, the two Game of the Year discs or their .iso files)
rem and makes a VR folder inside the game's own folder, with a desktop shortcut,
rem and offers to add it to your Steam library.  Safe to run again: it never
rem touches your saved games or settings.  Drop your game folder or both disc
rem images on this file if it cannot find the game by itself.
rem
rem Tools and hubs: Setup.bat -Quiet [-GamePath "<game folder>"] [-Json]
rem (README.md, "For tools and hubs").  Exit code 0 done, 1 no game, 2 error.
setlocal
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0files\setup.ps1" %*
set "RC=%ERRORLEVEL%"
echo %* | findstr /i /c:"-Quiet" /c:"-Json" >nul && exit /b %RC%
echo.
pause
exit /b %RC%
'@
$UninstallBat = @'
@echo off
rem No One Lives Forever VR Uninstall.  Removes everything Setup added: the VR
rem files, the launchers, the desktop shortcut and the Steam library entry.
rem Your saved games, settings and Game Tome notes are kept.  The game itself
rem is never touched.
rem
rem Tools and hubs: run tools\setup.ps1 -Uninstall -Quiet with PowerShell for
rem the exit code (this file deletes itself, so it cannot pass one back).
setlocal
set "SCRIPT=%~dp0tools\setup.ps1"
if not exist "%SCRIPT%" set "SCRIPT=%~dp0files\setup.ps1"
set "QUIET="
echo %* | findstr /i /c:"-Quiet" /c:"-Json" >nul && set "QUIET=1"
rem From the temp folder, so this window is not standing in the VR folder it
rem removes; all on one line, because this file is deleted as it runs, and
rem "(goto)" ends it without reading the file again (which would fail).
pushd "%TEMP%" & powershell -NoProfile -ExecutionPolicy Bypass -File "%SCRIPT%" -Uninstall %* & if not defined QUIET (echo. & pause) & (goto) 2>nul
'@
$CollectBat = @'
@echo off
rem No One Lives Forever VR Collect logs.  Puts the VR logs, the game's own
rem log and settings and a short description of this PC (Windows, graphics
rem card, VR runtime) in one zip on your desktop, ready to send us.  Nothing is
rem sent anywhere by itself.
setlocal
set "SCRIPT=%~dp0tools\setup.ps1"
if not exist "%SCRIPT%" set "SCRIPT=%~dp0files\setup.ps1"
powershell -NoProfile -ExecutionPolicy Bypass -File "%SCRIPT%" -Collect %*
set "RC=%ERRORLEVEL%"
echo %* | findstr /i /c:"-Quiet" /c:"-Json" >nul && exit /b %RC%
echo.
pause
exit /b %RC%
'@

# ---- stage ---------------------------------------------------------------
# One folder at the top of the zip, holding Setup.bat, the readme and the
# notices; everything Setup installs is in files\ under it, so the one file to
# double-click is the first thing a player sees.
$StageRoot = Join-Path $env:TEMP ("nolfvr-stage-" + [guid]::NewGuid().ToString('N').Substring(0,8))
$Top = Join-Path $StageRoot 'No One Lives Forever VR'
$Stage = Join-Path $Top 'files'
New-Item -ItemType Directory -Force $Stage | Out-Null
$missing = @()
foreach ($f in $Ship) {
    $src = Join-Path $Root $f.from
    if (-not (Test-Path -LiteralPath $src)) { $missing += $f.from; continue }
    $dst = Join-Path $Stage $f.to
    [System.IO.Directory]::CreateDirectory((Split-Path $dst -Parent)) | Out-Null
    Copy-Item -LiteralPath $src -Destination $dst -Force
    $len = (Get-Item -LiteralPath $dst).Length
    Write-Host ("  {0,-34} {1,10:N0} bytes   {2}" -f $f.to, $len, $f.what)
}
if ($missing.Count) {
    Remove-Item -Recurse -Force $StageRoot
    throw ("not built yet: " + ($missing -join ', ') + " - nothing was packaged.")
}
# THE GAME MANUAL BOOK. The Game Tome layer goes beside the host in a folder
# of its own (the host points the OpenXR loader at it), and the book itself at
# the top, where it can write the player's notes and keep them across updates.
# Built in its own project and dropped into gametome\; without it the release
# simply has no Game Tome row.
$Book = Join-Path $Root 'gametome'
if (Test-Path -LiteralPath (Join-Path $Book 'layer\GameTomeLayer.json')) {
    $hostBook = Join-Path $Stage 'host\GameTome'
    [System.IO.Directory]::CreateDirectory($hostBook) | Out-Null
    foreach ($f in @('GameTomeLayer.dll', 'GameTomeLayer.json')) {
        Copy-Item -LiteralPath (Join-Path $Book "layer\$f") -Destination $hostBook -Force
    }
    $tome = Join-Path $Stage 'GameTome'
    [System.IO.Directory]::CreateDirectory($tome) | Out-Null
    Copy-Item -LiteralPath (Join-Path $Book 'tome\tome.txt') -Destination $tome -Force
    foreach ($d in @('pages', 'sounds')) {
        Copy-Item -LiteralPath (Join-Path $Book "tome\$d") -Destination $tome -Recurse -Force
    }
    $n = (Get-ChildItem -LiteralPath $tome -Recurse -File).Count
    Write-Host ("  {0,-34} {1,10:N0} files   {2}" -f 'GameTome\', $n, 'the Game Tome book, and its layer in host\GameTome')
} else {
    Write-Host '  (no gametome\ folder: this release has no Game Tome book)' -ForegroundColor Yellow
}
# THE HOLODECK. The Game Or Die Features layer (closed, built in its own
# project, 64-bit for the host) goes beside the host in features\; the host
# points the OpenXR loader at it after the book's. Dropped into features\
# here; without it the release simply has no Holodeck rows.
$Feat = Join-Path $Root 'features'
if (Test-Path -LiteralPath (Join-Path $Feat 'GameOrDieFeatures.json')) {
    $hostFeat = Join-Path $Stage 'host\features'
    [System.IO.Directory]::CreateDirectory($hostFeat) | Out-Null
    foreach ($f in @('GameOrDieFeatures.dll', 'GameOrDieFeatures.json')) {
        Copy-Item -LiteralPath (Join-Path $Feat $f) -Destination $hostFeat -Force
    }
    # The holster gear's mesh and textures: the layer loads holgear\ from beside
    # its DLL and draws the belt on the Holodeck's training lane.
    $gear = Join-Path $Feat 'holgear'
    if (Test-Path -LiteralPath $gear) { Copy-Item -LiteralPath $gear -Destination $hostFeat -Recurse -Force }
    Write-Host ("  {0,-34} {1,10:N0} files   {2}" -f 'host\features\', 2, 'the Holodeck (Game Or Die Features layer)')
} else {
    Write-Host '  (no features\ folder: this release has no Holodeck)' -ForegroundColor Yellow
}
Set-Content -LiteralPath (Join-Path $Top 'Setup.bat') -Value $SetupBat -Encoding ASCII
Set-Content -LiteralPath (Join-Path $Stage 'Uninstall.bat') -Value $UninstallBat -Encoding ASCII
Set-Content -LiteralPath (Join-Path $Stage 'Collect logs.bat') -Value $CollectBat -Encoding ASCII
Copy-Item -LiteralPath (Join-Path $Root 'README.md') -Destination $Top
Copy-Item -LiteralPath (Join-Path $Root 'THIRD-PARTY-NOTICES.md') -Destination $Top
# The version Setup installs is the one it says it is: the script carries it.
$setupVer = Select-String -LiteralPath (Join-Path $Stage 'setup.ps1') -Pattern '^\$Version = ''([^'']+)''' | Select-Object -First 1
if (-not $setupVer -or $setupVer.Matches[0].Groups[1].Value -ne $Version) {
    Remove-Item -Recurse -Force $StageRoot
    throw ("tools\setup.ps1 says version " + $(if ($setupVer) { $setupVer.Matches[0].Groups[1].Value } else { '(none)' }) + ", this release is " + $Version + ". Nothing was written.")
}
# The Steam library's cover: the box art from the Game Tome's front page,
# cropped to the library's 2:3.
$cover = Join-Path $Root 'gametome\tome\pages\manual-000.jpg'
if (Test-Path -LiteralPath $cover) {
    Add-Type -AssemblyName System.Drawing
    $img = [System.Drawing.Image]::FromFile($cover)
    try {
        $bmp = New-Object System.Drawing.Bitmap 600, 900
        $gr = [System.Drawing.Graphics]::FromImage($bmp)
        $gr.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
        $srcH = [int]($img.Width * 1.5); if ($srcH -gt $img.Height) { $srcH = $img.Height }
        $from = New-Object System.Drawing.Rectangle 0, ([int](($img.Height - $srcH) / 2)), $img.Width, $srcH
        $gr.DrawImage($img, (New-Object System.Drawing.Rectangle 0, 0, 600, 900), $from, [System.Drawing.GraphicsUnit]::Pixel)
        $gr.Dispose()
        $bmp.Save((Join-Path $Stage 'tools\vrsplash.png'), [System.Drawing.Imaging.ImageFormat]::Png)
        $bmp.Dispose()
    } finally { $img.Dispose() }
    Write-Host ("  {0,-34} {1,10:N0} bytes   {2}" -f 'tools\vrsplash.png', (Get-Item -LiteralPath (Join-Path $Stage 'tools\vrsplash.png')).Length, 'the Steam library cover')
}
# WHAT THIS RELEASE SHIPPED, for the launcher's check: a game folder copied over
# this one from an older version brings that version's client back.
$shipped = foreach ($rel in @('game\Modernizer.rez', 'game\d3dstub.ren', 'game\DINPUT.dll')) {
    '{0}  {1}' -f (Get-FileHash -LiteralPath (Join-Path $Stage $rel) -Algorithm SHA256).Hash, $rel
}
Set-Content -LiteralPath (Join-Path $Stage 'tools\shipped.sha256') -Value $shipped -Encoding ASCII

# ---- the refusal ---------------------------------------------------------
#
# Belt and braces over the allow-list: walk what is actually staged and refuse
# on anything that looks like the game's own data, whatever put it there.
# The book's page-turn and pen sounds are ours, and are the only .wav allowed.
$bookSounds = Join-Path $Stage 'GameTome\sounds\'
$banned = Get-ChildItem -LiteralPath $StageRoot -Recurse -File | Where-Object {
    $_.Extension -match '^\.(rez|dat|dtx|abc|wav|sav|pcx|spr|ltb)$' -and $_.Name -ne 'Modernizer.rez' -and
    -not ($_.Extension -eq '.wav' -and $_.FullName.StartsWith($bookSounds, [StringComparison]::OrdinalIgnoreCase))
}
if ($banned) {
    $names = ($banned | ForEach-Object { $_.Name }) -join ', '
    Remove-Item -Recurse -Force $StageRoot
    throw "REFUSING TO PACKAGE: game data in the archive ($names). Nothing was written."
}
# Modernizer.rez is ours - it holds the client we compiled - but prove it is
# not a copy of one of the game's archives that happens to share the name.
$mod = Get-Item -LiteralPath (Join-Path $Stage 'game\Modernizer.rez')
foreach ($g in @('NOLF.rez','NOLF2.rez','NolfGoty.rez')) {
    $p = Join-Path $Game $g
    if ((Test-Path -LiteralPath $p) -and (Get-Item -LiteralPath $p).Length -eq $mod.Length) {
        Remove-Item -Recurse -Force $StageRoot
        throw "REFUSING TO PACKAGE: game\Modernizer.rez is the same size as $g. Nothing was written."
    }
}

# ---- archive -------------------------------------------------------------
$Out = Join-Path $Root $OutDir
New-Item -ItemType Directory -Force $Out | Out-Null
$Zip = Join-Path $Out ($Name + '.zip')
# Not Compress-Archive: it writes backslash entry names (see write-zip.ps1).
. (Join-Path $PSScriptRoot 'write-zip.ps1')
Write-ReleaseZip -Folder $StageRoot -Zip $Zip

# WHAT WAS SHIPPED, so a bug report can be matched to a build.
Write-Host ''
Write-Host ("archive: {0}  ({1:N1} MB)" -f $Zip, ((Get-Item $Zip).Length / 1MB)) -ForegroundColor Green
Write-Host 'contents:'
Get-ChildItem -LiteralPath $StageRoot -Recurse -File | ForEach-Object {
    $rel = $_.FullName.Substring($StageRoot.Length + 1)
    $h = (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.Substring(0, 16)
    Write-Host ("  {0,-34} {1}" -f $rel, $h)
}
Remove-Item -Recurse -Force $StageRoot
Write-Host ''
Write-Host 'Not yet tested. Extract it somewhere with a space in the path and run Setup.bat in its top folder.' -ForegroundColor Yellow
exit 0
