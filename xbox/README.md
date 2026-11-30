# AssaultCube on original Xbox

Play a local one-on-one bot deathmatch on the original `ac_desert` by makkE and Arghvark. Press Start to begin. Reach three frags to win, or lead when the 90-second clock expires. A tied score at time produces a draw. You respawn after two seconds and the bot returns after five. When you are fragged, the camera pulls back to show your fall. The right stick lets you look around until first-person play resumes.

Press X on the ready screen to select a 15-minute, one-bot Deathmatch, matching the stock Windows Singleplayer menu default. It uses official free-for-all starts and has no frag limit. After a death, tap and release RT after two seconds to respawn. Press X again at the ready or result screen to select Quick Duel.

The 15-minute match uses the Windows Good bot profile and the map's original waypoints. Your opponent picks a name, a CLA uniform and one of the five primaries. It can circle-strafe, jump, hunt a last-seen player and seek supplies. Barrels and crates break its sightline and stop its shots. Quick Duel keeps its easier rifle bot.

| Control | Action |
| --- | --- |
| Left stick | Move and strafe |
| Left stick forward / back on the well ladder | Climb / descend. Center the stick to hold position |
| Right stick | Turn and aim vertically |
| A | Jump |
| B | Hold to crouch |
| Back | Hold for the overhead map |
| Right trigger | Hold for automatic rifle or SMG fire. Tap for each sniper, carbine, shotgun or pistol shot or knife swing |
| X | Reload from reserve ammunition. An empty magazine reloads automatically when reserves are available |
| Left trigger | Hold to scope the AD-81 at a 50-degree horizontal FOV with reduced stick sensitivity. Release to return to the normal 90-degree view. |
| Y | Before a match, cycle through the MTP-57 rifle, A-ARD/10 SMG, TMP-M&A carbine, AD-81 sniper rifle and V-19 shotgun. During play, switch between the chosen primary and the MK-77 pistol |
| D-pad down | Draw the knife or return to the previous firearm. A knife frag scores two points and scatters the original six fragments |
| D-pad right | Equip a collected grenade. Hold RT to pull the pin and release to throw. The two-second fuse starts at the pin pull |
| Start | Begin a match, pause during play, or play again from the result screen |
| D-pad left | Hold for the scoreboard in a LAN or 15-minute bot match |
| D-pad Up | Open the system menu from any screen |
| LT + RT + Back + Black | Hold for one second to reboot |

The system menu pauses an offline match and its audio. A LAN match continues while the menu is open. Use D-pad Up/Down and A to select Resume, Return to dashboard, Restart Xbox, or Shut down Xbox. For the last three, release A and press it again to confirm. B cancels or returns to the game.

Controllers can be plugged in or replaced while the game is running. Any of the four ports can control the duel. The title and result screens show the number of connected controllers.

The first-person rifle, SMG and carbine use their original 1024x512 textures. The pistol, knife and hands use 512x512 textures. Each has a 256-color palette and offline mipmaps.

The HUD shows frags, time remaining, health, and armour. The large ammo count is the magazine and the smaller count is the reserve, as on PC. The crosshair disappears during a reload. Walk over the map's ammo, health, helmet, and armour pickups to collect them. Both fighters can collect supplies. Akimbo gives you dual pistols for 30 seconds. Look directly at the opponent to see their name above the equipment HUD.

The radar and overhead map show the well water and map models, including barrels and crates. The player marker pulses briefly when you fire, reload, or switch weapons.

Rifle and pistol reports overlap during a burst. Gunfire, impacts and map sounds follow the camera when you look around after a frag.

At 48 kHz the Xbox requests 256 stereo frames per audio buffer (5.33 ms). With nxdk SDL versions that force a 1024-frame buffer, the build compiles a local copy of the Xbox SDL driver that honors the request. In a physical SMG replay, the median time from the input poll on a firing frame to the start of its buffer at the AC97 digital output went from 33.4 to 8.9 ms across 44 shots per build. The 95th percentile went from 42.2 to 10.9 ms. The measurement ends at the console output and excludes controller transport and external audio equipment.

To check burst timing, record two SMG bursts separated by a reload over HDMI and run `python xbox/tests/smg_audio.py before.wav after.wav`. The script locates the original SMG attack in the recorded PCM and compares consecutive shot intervals to 80 ms.

To compare HDMI recordings, begin a local rifle burst within the first four seconds of each capture and run `python xbox/tests/rifle_audio.py before.wav after.wav`. The reported prior-shot gain measures how much of the preceding rounds remains audible under the next shot.

The map supplies six ambient sound sources. The courtyard has stereo wind and a distant hawk, water becomes audible near the well, and three air conditioners can be located by ear.

Local rifle and pistol impacts use the crosshair depth of the map and its props. A round that hits a barrel throws sparks at the barrel. Bullet holes on level surfaces last ten seconds and fade over the final second, including during sustained fire from both fighters.

The bot uses the original player model scale and animated head position for hit detection. The rifle and pistol deal their normal damage to both the head and torso.

The Xbox selects 1280x720 at 60 Hz when enabled in the console video settings and supported by the cable. It falls back to 640x480. Gunfire briefly brightens the baked light grid around either fighter. Walls, floors, props, pickups and both fighters' models use that lighting. When the bot runs out of rifle ammunition it draws the MK-77. Both guns use their original animated models, muzzle positions and moving stencil shadows. The HUD updates its frame counter every two seconds.

## Build and run

From the repository root, install the Python asset-baking dependencies and bake the four LAN maps, character poses, textures, pickups, and sounds from the bundled game data.

```sh
python -m pip install "Pillow>=11.2.1" numpy soundfile
python xbox/bake.py
```

This branch uses [XODK](https://github.com/ZacharyLeahan/xodk). Use the [v0.1.2 SDK package](https://github.com/kooscode/xodk/releases/tag/v0.1.2) and LLVM 21.1.8, or build the fork at `a86bb6e` with `make sdk` and use its `build/sdk/xodk` directory. From the game repository root on Linux:

```sh
make -C xbox -j4 XODK_DIR=/absolute/path/to/xodk iso
```

On Windows, run `xbox/build-msys.sh` from an MSYS2 MinGW64 shell with GNU make, Python 3 and G++ installed. Set `XODK_SOURCE` to the matching fork checkout, `XODK_DIR` to the unpacked SDK and `XODK_LLVM` to the [portable LLVM-MinGW 21.1.8 toolchain](https://github.com/mstorsjo/llvm-mingw/releases/tag/20251216). Use absolute MSYS paths. For a disc image, set `EXTRACT_XISO` to a native Windows `extract-xiso.exe` and run `bash xbox/build-msys.sh -j4 iso`. The script builds the Windows XBE packer from the fork.

Copy `xbox/build/xbox/default.xbe` into its own Games folder on a homebrew-capable Xbox. The XBE includes all four maps and their assets. XBMC can launch it over FTP with `SITE RunXBE F:\Games\AssaultCube\default.xbe`. For xemu, mount `xbox/build/AssaultCube.iso` as the DVD and press **Start** for the bot duel or **A** for LAN discovery.

xbased 1.2.15 and 1.2.25 stop during XODK startup on the unimplemented retail kernel function `RtlVsnprintf` (ordinal 363). The earlier nxdk build remains available in the published releases.

## Shared gameplay and platform code

The PC client, dedicated server, and Xbox match consume the same `playerstate` class and weapon and item definitions in `source/src/playerstate.h` and `source/src/weaponstats.inc`. The Xbox runs the original free-for-all spawn loadout, gun statistics, pickup limits, and armour damage calculation for both fighters.

| Xbox file | Responsibility |
| --- | --- |
| `platform_xodk.c` | Xbox entry point, controller input, SDL audio mixing, video mode selection, and reboot |
| `ambience.c` | Loop the map's ambient sounds and apply each source's volume and hearing radius |
| `controllers.c` | Track attached SDL controller instances across USB disconnects and device-index changes |
| `match.cpp` | Portable local duel, bot decisions, active weapons, item timers, respawns, and intermission |
| `navigation.c` | Map collision, line of sight, and shortest walkable paths around obstacles |
| `gpu_render.c` | NV2A world and model drawing, skybox, HUD, and vblank presentation through XODK OpenGL and SDL3 |
| `bake.py`, `bake_gpu.py`, `bake_lighting.py`, `assets.s` | Import and embed the original map, lighting, models, textures, and sounds |

The Xbox duel uses its own bot AI and movement code. The renderer includes the original map props, diagonal walls and ledges, and sloped floors and ceilings. The player can choose the rifle, SMG, carbine, sniper rifle or shotgun and carries the pistol and knife.

## Verification

The XODK v0.1.2 build booted on a 64 MB xemu configuration and started a one-bot duel on `ac_desert`. In a separate session, **Join LAN Game** found a stock Windows 1.3.0.2 server. The Xbox and Windows players stayed connected through all four bundled maps. The SDL3 virtual-controller swap and portable duel regressions passed. The original-hardware measurements below were made with nxdk builds. Physical-console validation of the XODK build is pending.

With baked assets and host C and C++ compilers on PATH, run `python xbox/tests/run.py`. Set `CC` and `CXX` to select the compilers. The regression uses the actual map and crosshair ray and player-cylinder intersection for the opening volley, then checks bot pursuit, frags, respawns, the score and time limits, and rematch reset.

For the input regression, compile `controllers.c` and `tests/controllers.c` together with desktop SDL3 and run the resulting executable with two free controller slots. It replaces a virtual gamepad between frames, discards queued device events, and checks Start on the replacement while the other pad stays open.

On November 24, 2026, XBE SHA-256 prefix `583a61ed` booted on physical Xbox after FTP readback. Player-one KVM input scored the opening frag, reloaded the rifle from 10/40 to 20/30, switched to the pistol, and fired it. The bot respawned, pursued and killed the player, and won 3–1. Start reset the score to 0–0, health to 100, and the clock to 1:30. Both sticks changed the player view in the rematch. The short input sequence in `bot-match.json` exercises the opening burst, reload, and weapon switch using the ESP-KVM scenario runner. Use a live video stream to review its screenshots.

On November 24, 2026, build `aa84a666` ran on the physical Xbox at native 1280x720. The earlier CPU build (`1fa49730`) rendered at 320x240. The KVM replay used the opening rifle burst, reload, pistol switch, return fire, bot pursuit, and respawns.

| Physical Xbox sample | CPU build | NV2A build |
| --- | ---: | ---: |
| Opening courtyard | 32.1 FPS | 60.0 FPS |
| Nine combat and result captures | 32.1–35.1 FPS | 59.5–60.0 FPS |
| Separate rematch, after moving and turning | — | 59.0 FPS |

Each reading counts game frames completed over approximately two seconds. The samples do not measure unique scanouts or worst-case frame time. The HD replay finished 3–1 to the bot, and Start began a fresh match.

xemu 0.8.139 booted the same XISO with HD enabled and with the 4:3 fallback. The emulated controller started the duel, scored a rifle frag, reloaded, switched to the pistol, fired, and turned down a corridor.

### Frame pacing on the original Xbox

Build `38ac0d41` was tested at 720p with one bot, an opening rifle burst, a steady right-stick turn, forward movement, and a turn in the opposite direction. The instrumented previous build (`53a596b5`) recorded ten two-refresh intervals and one three-refresh interval in 719 intervals. Two fresh launches of the revised build each recorded 719 consecutive one-refresh intervals. Worst measured intervals were 50.00 ms before and 17.06 and 16.84 ms after. Camera rotation at fixed stick deflection advanced by 0.887 degrees each frame in both revised runs. These measurements cover presentation register writes on the console. TV processing and end-to-end input latency were outside the test.

For a trace, place an empty `frame-trace.on` beside the installed XBE and start a match. After 720 frames, the title saves `frame-trace.bin` in that folder. Run `python xbox/tests/frame_trace.py frame-trace.bin` on the host to inspect refresh intervals. Add `--work input-times.bin` from the same run to measure the first death-camera and respawn frames from controller sampling through GPU completion. Remove or rename the marker before the next launch to disable recording.

On the original Xbox at 720p, build `e299b78e` took 17.26 ms of work on the first rifle death-camera frame and displayed the previous frame for two refreshes. Drawing opaque actors before the map in build `d1df0c8c` reduced that work to 15.72 ms in each of two repeats. Both 720-frame captures held one refresh throughout.

### Right-stick latency

The physical Xbox timing test pairs a changed XID report in the USB completion callback with the presentation of the first frame turning in the requested direction. Both endpoints use the Xbox performance counter. The pixel check additionally requires a change in a row of scene samples taken from the completed framebuffer. The measurements exclude stick mechanics, USB travel before the callback, panel scanout and TV processing.

With the animated bot and PC weapon camera (commit `c945d2d01`), two 720p runs gave median delays of 20.8 and 18.6 ms at 58% stick travel, and 14.3 and 20.5 ms at 15% travel. All 54 eligible onsets turned the camera, with delays from 12.0 to 31.6 ms. Each run captured 720 frames on consecutive refreshes.

| Right-stick step | Previous build | Revised run | Revised repeat with pixel check |
| --- | ---: | ---: | ---: |
| 58% travel, median USB arrival to presentation | 25.0 ms (17 turns) | 21.0 ms (18 turns) | 17.9 ms (18 turns) |
| 15% travel, turns detected within 100 ms | 0 of 4 | 4 of 4 | 4 of 4 |

In the pixel-checked run the 58% steps took 12.2–27.4 ms. Both revised captures presented 720 frames over 719 consecutive refresh intervals. The regular play XBE was `78a266fb`. The right stick uses a 12% circular deadzone. The game reserves time for a slow recent frame and samples the pad later when the GPU has headroom.

To reproduce this historical USB timing measurement on the nxdk branch, build with `make -C xbox AIM_TRACE=1` and place `frame-trace.on` alongside the XBE on the HDD. From the ready screen, start the duel with a rifle burst. Alternate horizontal right-stick reports of ±19000 and ±5000 with neutral gaps. Keep the game running for at least 16 seconds after the first stick pulse. Retrieve `aim-usb.bin`, `frame-trace.bin` and `input-times.bin` from the title directory, then run:

```sh
python xbox/tests/aim_latency.py aim-usb.bin frame-trace.bin --pixels input-times.bin
python xbox/tests/frame_trace.py frame-trace.bin
```

The analysis excludes capture boundaries, respawns and trials where the camera was already turning. A normal build uses the stock SDL Xbox controller driver.

### Camera response and motion

Build `c13dff1a` uses a 10% circular aiming deadzone and a progressive response curve. Horizontal sensitivity reaches 150 degrees per second before boost. Holding the stick at the horizontal edge ramps to 220 degrees per second over 0.4 seconds. Releasing or reversing resets the boost. Vertical sensitivity reaches 105 degrees per second with a pitch limit of 75 degrees in either direction. These values are specific to this port. The controller menu in THE FINALS was a reference for independent horizontal and vertical sensitivity, response curve and boost ramp. [Controller menu screenshot](https://cdn.mos.cms.futurecdn.net/suqdRGeWho7ieBpFEQktCT.jpg)

At 720p on the physical Xbox, a 15% stick pan moved 0.070 degrees per refresh, a 47% pan moved 0.702, and the sustained full turn moved 3.666. The previous version measured 0.092, 0.996 and 2.483 respectively. The turn sweep and a separate walking and combat replay each delivered 719 consecutive single-refresh intervals. The longest intervals were 16.97 and 16.71 ms.

On unobstructed ground, movement now follows the PC friction curve. Holding the stick reaches half the requested speed in about 82 ms. Releasing it halves the remaining speed in the same time. Air, ladders and water use their own PC friction values. The bot blends the original six running poses by distance traveled.

### Strafe tracking on ac_desert

The Xbox port shares some of the visible opponent's angular motion during small two-stick corrections. Build `6ddbe28b` gives this assistance a constant gain near the torso and gradually fades it near the edge of the aiming cone. Full horizontal stick immediately selects the ordinary turn rate.

The physical Xbox replay starts a fresh duel, holds Start for 200 ms, then alternates the horizontal left stick between +22000 and -22000 every 500 ms. The right stick follows 70 ms after each reversal at the opposite sign and magnitude 9000. Start with neutral right stick and leave fire released. Enable `frame-trace.on` and record the first 720 frames. For a sidearm encounter, write `pistol` into the marker to start the capture when the bot equips its pistol. The `impacts.bin` file stores one little-endian 16-bit live bullet-hole count per frame. Write `ammo` into the marker to start recording when the bot seeks ammunition. Each five-byte `bot-ammo.bin` row contains the signed pickup index (-1 when idle), then the rifle magazine, rifle reserve, pistol magazine and pistol reserve as unsigned bytes. The companion `bot-aim.bin` records the bot�s yaw and pitch in radians, player health, and the bot�s weapon sound for each frame (little-endian `<2f2i`). Run `python xbox/tests/strafe_tracking.py tracking.bin` and `python xbox/tests/frame_trace.py frame-trace.bin`.

| Opening life, visible strafing frames only | Previous run 1 / 2 | Revised run 1 / 2 |
| --- | --- | --- |
| Measured frames | 214 / 216 | 219 / 215 |
| Crosshair intersected the bot | 38.8% / 38.4% | 57.1% / 89.8% |
| Median projected distance to torso at 720p | 31.4 / 25.4 px | 16.0 / 7.6 px |
| 90th percentile distance | 119.1 / 125.9 px | 33.2 / 19.7 px |

Each capture recorded 719 consecutive single-refresh intervals. The KVM runs the same sequence in wall-clock time. Input transitions can land on different Xbox frames, so keep the individual results when comparing builds.

In a separate release test, the reticle was on the bot immediately before a full-right input. The camera turned +2.548 degrees on the first presented frame containing that input, and -2.548 degrees on the first frame containing the subsequent full-left input.

### Compare aim assist by hand

At the ready or rematch screen, press D-pad Left for Classic or Right for Tuned, then press Start. Tuned is selected on launch. Each setting stays active through the duel and subsequent rematches until changed.

Place `duel-trace.on` beside the installed XBE before launching to record each match in memory. At intermission the game writes the latest completed match for its profile to `classic.bin` or `tuned.bin`. Both recordings survive a profile switch. Retrieve them through XBMC before playing another match with the same setting. Run `python xbox/tests/duel_tracking.py classic.bin tuned.bin` to inspect direct strafe reversals, small away-input onsets and reacquisition after restored line of sight. The analyzer infers away inputs from stick direction and target bearing. A zero event count means that match did not exercise the case.
