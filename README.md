# No One Lives Forever VR

No One Lives Forever (2000) in room-scale VR: native stereo, head tracking
and motion controls, through OpenXR.

This is a mod. It ships no game content: you supply your own copy of NOLF.

**Watch the video:** [No One Lives Forever in VR (it's a swinging 60s spy game)](https://youtu.be/IrHUTnWPAw8)

---

## Install

1. Download **No One Lives Forever VR Installer.exe** from the
   [latest release](https://github.com/GameOrDie007/No-One-Lives-Forever-VR/releases/latest)
   and run it. Windows may say it protected your PC: choose More info, then
   Run anyway.

2. Press **INSTALL**. It finds your NOLF (it looks in the usual places on
   every drive and in the Windows list of installed programs) and makes a `VR`
   folder inside the game's own folder, with a desktop shortcut. It offers to
   add the game to your Steam library too, so it shows up in SteamVR.

   **Your original copy is never written to.** The VR game runs from its own
   copy in the `VR` folder, so you can keep playing the flat game exactly as
   before. With only the discs, the `VR` folder goes in your Documents folder.

   On a copy that has never been run, setup starts the original game once, in a
   small window, to build its font cache. The window closes on its own.

3. Connect your headset: start streaming in Virtual Desktop, or start SteamVR
   or Meta Quest Link. With a SteamVR headset (a Steam Frame, an Index), start
   SteamVR first and then the game, and the game uses SteamVR by itself.

4. Start **No One Lives Forever VR** from the desktop shortcut (or from Steam),
   then put the headset on.

If the headset is not connected yet, a notice says the game is waiting for it.
After a minute with no headset, the game starts on your monitor instead, as
the original. To play on the monitor on purpose, use
`No One Lives Forever (flat).cmd` in the `VR` folder.

The desktop shows a steady view from your right eye while you play, for
streaming or recording: it follows your turns but not the small movements of
your head, and keeps the horizon level (VR Options > Screen and Aim > Steady desktop
view turns it off for the plain eye). Alt-tab freely: the game keeps running
in the headset. Alt+Enter turns that view into an ordinary window you can move
and resize, and back to full screen; the game remembers which you chose.

**What you need:** *No One Lives Forever*, Game of the Year edition, patched to
1.004 (the release with the four bonus missions); a PC VR headset with an
OpenXR runtime (developed on a Quest 3 over
[Virtual Desktop](https://www.vrdesktop.net/), and played on a Steam Frame over
SteamVR; Meta Quest Link provides OpenXR too, untested); and Windows 10 or 11,
64-bit.

**Installing by hand:** download `No-One-Lives-Forever-VR-<version>-PCVR.zip`,
unzip it anywhere, open the `No One Lives Forever VR` folder and double-click
`Setup.bat`. It does the same as the installer. If it cannot find your game,
drag your game folder onto `Setup.bat`, or drag both GOTY disc images (`.iso`)
onto it at once, and it builds the game from the discs. A `.zip` of an
installed folder works too.

**Updating to a new version:** run the installer, or the new version's `Setup.bat`. It updates
the `VR` folder and keeps your saves, settings and Game Tome notes. Coming
from 1.2 or earlier (which ran from the folder you unzipped), drag that old
version's `game` folder onto the new `Setup.bat`, and your saves and settings
come with it.

**Uninstall:** `Uninstall.bat` in the `VR` folder removes everything Setup
added, the shortcut and the Steam entry included. Your saves and settings stay,
and come back if you install it again. The game itself is never touched.

If something goes wrong, double-click `Collect logs.bat` in the `VR` folder.
It saves a zip of the latest logs on your Desktop to send with your report.

Nothing needs to be installed for any of this: no Python, no runtime. Setup is
PowerShell, which Windows already has.

---

## Controls

Right hand aims and fires; the gun sits where your controller is.

| control | does |
|---|---|
| left stick | move |
| right stick | turn |
| right trigger | fire |
| left trigger | use / activate |
| Y (left) | reload |
| A (right) | jump |
| B (right) | duck |
| left grip | run |
| X (left) | flashlight |
| right stick click | weapon wheel: click, point with the stick, trigger or click to take |
| menu button (left) | the menu |
| right stick up | next ammo type, and a gadget's second mode |
| hold left stick click | the mission objectives |
| left stick click, in the menu | photo mode: hides the menu so you can look around the paused world; a trigger saves a picture to the Screenshots folder; click again to bring the menu back |
| hold the Meta button | recenter (also VR Options > Recenter) |

**On the Steam Frame** the left controller has a D-pad instead of X and Y, so
the buttons are laid out like a gamepad:

| control | does |
|---|---|
| A / B | jump / duck |
| Y / X | use / reload |
| D-pad left / right | previous / next weapon (the trigger takes it) |
| hold left stick click | the mission objectives |
| D-pad down | holster |
| D-pad up | quick save |
| right shoulder | next ammo type |
| Menu or View | the menu |

Triggers, grips, sticks and stick clicks work as on the Quest. In the menus
the D-pad moves the selection, A picks and B goes back. Or point: hold the grip
on your gun hand, and a dot shows where your hand points on the menu; pull the
trigger to pick what it is on.

**Change any button: VR Options > Controls.** Each controller keeps
its own map, and the page shows the one in your hands. A button only ever does
one job, so to swap two actions set one of them to (none) first. Reset to
defaults puts everything back. Pushing the right stick up or down can
be a button too: set Jump to Right stick up and Duck to Right stick down, as
many VR games do, and A and B are free for other actions. The fire trigger, the
grips, moving and turning, and the menu button stay where they are.

A red dot marks where the gun is pointing, on the surface or the body it will
hit. A green reticle in the middle of your view means there is something
there you can use: pull the left trigger and it is used, even if your hand is pointing a
little off it. Through a scope, the shot leaves from the scope itself, so
anything you can see in it you can hit. Getting shot rumbles the controller on
the side the shot came from.

**Two hands on a pistol:** with a pistol out (P38, revolver, Contender, Luger),
bring your other hand to the gun and hold its grip, and a second hand appears on
the pistol's grip. While it is there, that grip does not make you run. It is
for the look and feel only; aiming is the same either way.

**Left-handed? VR Options > Hands and Weapons > Leftorium (left-handed)** swaps the hands: the gun
and its trigger go in your left hand (drawn as a left-handed gun), the
flashlight in your right, and the hand buttons above swap sides with them. The
sticks stay where they are (move on the left, turn on the right) unless you
also turn on Swap sticks, which works with or without the Leftorium. The
menu button stays where it is, and the handlebars on the vehicles work either
way.

**On the motorcycle and the snowmobile**

| control | does |
|---|---|
| left trigger (on), X (off), near the vehicle | get on / get off |
| right trigger | throttle |
| left trigger | brake, and reverse when stopped |
| left stick left/right | steer, analog: a small push is a gentle turn |
| both grips, then turn your hands | steer with the handlebars, like a real bike |
| A (right) | wheelie (motorcycle only), one per press |

## Multiplayer

**Multiplayer > Game Or Die Server** joins my server, which always has a
deathmatch running with bots, so there is someone to fight whenever you join.
**Player Customization** sets your name, your character and your team.

When you die, you see the whole match as a model on a table in front of you,
with a pin for every player. Look at a pin to see who it is, and press A to
ride along with that player; A or B brings you back. The same table shows behind the menu
while the match keeps running. Kills, sprees and your record and rank are
called out and kept in the Game Tome's diary.

## Options

**Options** in the headset is short: VR Options first, then Game,
Performance and Sound. Display, Controls (keyboard, mouse and joystick),
Interface and Jukebox are behind **Show advanced options**. Open Options from
the pause menu or the main menu.

**Physical or Buttons?** Before your first new game the headset asks how you
want to play. Physical draws from holsters on your body, reloads by hand,
swings to punch, crouches when you crouch, and shows a wrist display and
the ammo on the gun; Buttons keeps everything on the controller buttons. Change it any time on VR Options > Physical Play.

**Game Tome.** The pause menu's Game Tome row opens the manual as a book
in your off hand: turn pages with your main hand, write notes with it, and
close it with B, Y or Menu. Your notes are kept in the `GameTome` folder, and
Setup brings them over when you update.

**VR Options** has Recenter and a row for each of these pages:

- **Turning and Moving:** snap or smooth turning, turn speed, swap sticks,
  Walk direction (Body, Head or Off hand: which way the stick's forward
  goes), Analog walking (how far you push the stick sets your speed),
  steering with both grips.
- **Your Body:** Show body and See yourself in mirrors (both on), head
  bob, Crouch for real, and Room-scale with Wall fade (both on): walk around
  your room and Cate walks with you, and walls stop her. Put your head into a
  wall and the view goes dark until you step back.
- **Hands and Weapons:** the Leftorium (left-handed play), whether the gun
  follows your hand, the gun's size, how far it follows your hand, weapon sway,
  controller rumble and its strength, the gun's position in your hand (forward,
  up and sideways, on every gun), and Cate's hands (on by default): her own gloved hands on your
  controllers, curled round the gun you hold, in the gloves of the outfit she
  is wearing (Setup makes those from your copy of the game).
- **Physical Play:** use the game with your body. The first row sets them all
  at once (Buttons or Physical); every button way keeps working either way.
  - **Holsters on the body:** grip at your gun-side hip for the pistol, over
    your gun-side shoulder for the long gun, at your chest for the current
    gadget, at the front of your belt for the coin and lipsticks. Grip at a
    holster again to put the weapon back. Holster height moves them all.
  - **Manual reload:** the reload button drops the clip; grip at the pouch on
    your other hip and bring the new clip to the gun. You see the clip in your
    hand until it goes in.
  - **Rack the slide:** with Manual reload, a gun you fired empty takes its
    new clip with the slide back. Grip the top of the gun with your other hand
    and pull it back, and it fires again. The slide moves with your hand.
  - **Swing to hit:** a fast punch lands. As in the original game, only a blow
    to the head of someone who has not seen you takes them down.
  - **Wrist display:** health and armor on the open end of your off-hand
    glove's cuff; turn the cuff toward you to read it.
  - **Ammo on the gun:** the rounds in the clip and the rounds left, on the
    open end of your gun hand's cuff. It turns red when the clip is empty.
  - **Glasses to your eyes:** Cate's sunglasses (camera, mine detector,
    infrared) go on when you raise them to your eyes, and stay on when you
    lower your hand; the trigger then takes photos. Bring your hand back to your
    eyes and squeeze the grip to take them off.
  - **Throw by hand:** with the coin or a lipstick, hold the trigger, swing and
    let go. It flies the way your hand was moving, as hard as you threw it.
  - **Two hands on long guns:** with a rifle, SMG or shotgun, grip its front
    with your other hand and it aims from hand to hand, steadier. Open your
    hand to go back to one.
- **Screen and Aim:** the aim dot and its size, VR captions, large menu text,
  the steady observer view, and Resolution: how sharp the world is, as a
  percentage of your headset's own resolution (100 by default). It applies the
  next time you start the game; lower it if an older graphics card cannot hold
  90 fps.
- **Controls:** which button does what (see Controls above).

**On an omnidirectional treadmill** (Omni One, KAT Walk and the like), set
**Walk direction** to Head and turn Analog walking on. Forward then
follows wherever you face, turning your body turns you in the game, and your
pace sets your speed: walk slowly to creep, speed up to run. The right stick
still turns you if you want it to.

## What works, and what does not

**Works, confirmed in a headset:** the whole world in stereo at 90 fps, head
tracking, motion-controlled aiming and firing, scopes, the weapon wheel,
haptics, the motorcycle and the snowmobile, the HUD in both eyes, menus and
loading screens as a world-locked panel, doors, lifts, glass, characters and
their attachments, subtitles and the dialogue chooser, alt-tab, and a desktop
view for streaming or recording.

**New in 1.1, also confirmed in a headset:** your own body when you look down,
with legs that walk as you move; mirrors that reflect the room and show you in
them, holding your gun; the world drawn at your headset's full resolution; the
guns' metallic sheen; characters and objects lit by the lamps around them; a
second hand on pistols; the steady desktop view; the red dot centered in a scope;
and SteamVR headsets such as the Steam Frame.

**Known issues:**

- Faster headsets: by default the game runs at 90 frames a second and asks
  the headset for 90 Hz where its software allows it. To play at 120 or
  144 Hz, turn on VR Options > Screen and Aim > **Match headset refresh rate**
  (applies next start). Jumps then go a few centimetres higher; everything
  else keeps its speed.
- The game has not been played end to end in VR. Individual missions have.
- The controls are mapped for Meta Quest (Touch) controllers, which is what
  Virtual Desktop, Meta Quest Link and SteamVR-with-a-Quest all present, and
  for the Steam Frame's own controllers. Valve Index, HTC Vive and Windows
  Mixed Reality controllers have their own mapping too (on the Index, hold
  left B for the menu; on the Vive and WMR the top and bottom of the pad are
  the face buttons). Those three have not been tried in a headset.
- In Mastermind's fifth scene, two mirrors facing each other show each other
  as plain glass.
- Dialogue text could be larger; it is limited by the font sheet.
- Some lamps in dark interiors read dimmer than they should. This may already
  be fixed: several lighting settings were among the ones setup switches on
  (see below), and it has not been re-checked since.
- Multiplayer has been played on the Game Or Die server with bots (see
  Multiplayer below). Joining other servers and hosting are not on the menu.

**Setup switches on features the game leaves off.** NOLF reads its options
through console variables, and one that does not exist reads as zero, so an
install whose Options pages have never been opened runs with gore, water
animation and the sky switched off, and nothing says so. The installer repairs
that from your own retail values and never changes a setting you have already
chosen. You can re-run it yourself:

```
powershell -ExecutionPolicy Bypass -File tools\repair-settings.ps1
```

**HD texture packs are not supported yet.** With the community's ESRGAN x4 pack
in `game\custom`, a level can take several minutes to load behind a frozen
loading screen, and the game can close while it loads. Keep `game\custom` empty
for now; support is planned for a later update.

**The main menu changes on a Friday.** That is not a fault and not ours: the
Modernizer this is built on picks a different main-menu layout by the date, a
casual one on Fridays and a winter one from 15 December. Same items, different
art. Add `-PlainMenu` to the launcher to pin the ordinary one.

**Testing aid.** From a command prompt in the `VR` folder,
`"No One Lives Forever VR.cmd" -God` starts a session with god mode, every weapon and every
mission unlocked. It lasts for that session only.

Bug reports with a level name and a screenshot help the most.

---

## For tools and hubs

`Setup.bat` takes the same switches as every Game Or Die port:

| switch | does |
|---|---|
| `-Quiet` | no questions, no pause, no Explorer window |
| `-GamePath "<folder>"` | install for this game folder (or a disc, an `.iso`, a `.zip`); several separated by `;`; no searching |
| `-Json` | print the result as JSON on stdout, nothing else |
| `-Detect` | change nothing; report the game and the install |
| `-AddToSteam` | with `-Quiet`: add the Steam library entry |
| `-CloseSteam` | with `-Quiet`: close Steam to write it (started again after) |
| `-NoSteam`, `-NoShortcuts` | skip the Steam entry or the desktop shortcut |

Exit codes: 0 done, 1 no game found, 2 error. `files\setup.ps1 -Uninstall`
and `-Collect` do what `Uninstall.bat` and `Collect logs.bat` do.

## What this is built on

Every project this stands on:

- **Monolith Productions** made *No One Lives Forever* (2000), and released the
  **NOLF Source Code v1.003** in 2001. The rights today sit with
  Nightdive/Ziggurat.
- **[haekb/nolf1-modernizer](https://github.com/haekb/nolf1-modernizer)** is the
  modernized client this forked. It fixes the mouse, the framerate and the
  resolution handling that 2000 could not have anticipated. The VR work is a
  branch of that, and it would not have been startable without it.
- **[DR-89/fear-vr](https://github.com/DR-89/fear-vr)** is where the technique
  comes from: render the world twice per frame, once per eye, and leave the
  simulation alone. No line of its code is here (F.E.A.R. is a different engine
  and a different renderer), but the idea and its proof are theirs.

## Building from source

Nothing needs building to play: the release zip is complete. To build it
yourself:

1. Install Visual Studio 2019 Build Tools with the C++ desktop workload
   (the v142 toolset; the client and the renderer are 32-bit, the host 64-bit).
2. Clone this repository, then the game client into `src\nolf1-modernizer`:
   it is the `nolfvr` branch of the nolf1-modernizer fork on the same GitHub
   account as this repository.
3. Download the [OpenXR.Loader 1.1.61](https://www.nuget.org/packages/OpenXR.Loader/1.1.61)
   package from NuGet (it is a zip) and extract it into `libs\openxr`.
4. Copy your installed NOLF into a folder named `game` at the top of the
   repository, so there is a game to build into, then from PowerShell:
   `tools\build.ps1` (the client), `tools\build-renstub.ps1` (the
   renderer), `tools\build-vrhost.ps1` (the OpenXR host) and
   `tools\build-dinput-proxy.ps1`. `tools\make-release.ps1` packages a zip.

## License

The client shell is derived from the NOLF Source Code v1.003 and, like
nolf1-modernizer before it, remains bound by the EULA that the source release
was distributed under. That license is non-commercial: the source was put out
by Monolith in 2001 for people to modify their own copy of the game with, and
nothing here is offered on any broader basis.

Note: the `readme.txt` shipped with the v1.003
source lists `V. END USER LISCENCE AGREEMENT (EULA)` in its contents and then
prints the introduction again in its place, so that file does not actually
contain the terms, and neither this repository nor nolf1-modernizer carries a
copy of them. The obligation is real regardless (it was accepted when the
source was obtained), but if you need to read the text, get it from the
original distribution rather than from anything in this tree.

The renderer (`host/renstub`), the OpenXR host (`host/`) and the tools are our
own work, and are offered under the same terms, because a build of this project
is a derivative of the whole.

**Never sold, never monetized.** If you fork this, keep it that way.

No game data is included in this repository or in any release archive.

Two third-party files ship in the archive, `SDL2.dll` (zlib license) and the
OpenXR loader (MIT); their notices are in `THIRD-PARTY-NOTICES.md`.

---

**Get an email when the next port ships:** follow [Game Or Die on Patreon](https://www.patreon.com/cw/GameOrDie) for free. Ports are never paywalled.
