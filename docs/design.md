# Underdeck: design

A touch dashboard for Linux that sits on a second screen: media controls, system monitor and,
later, more. It is built for fun, for its owner and friends. The Corsair Xeneon Edge is the
screen it is designed and tested for first. Other screens work too.

Status: approved by the owner and largely built; see "Built so far".

## Built so far (2026-12-30)

Built: the focus-free window, media with system, per-player and per-program volume, the system monitor, the
three styles, the Customise panel with move and resize, saved looks, first-run setup (screen
and touch), tray and autostart, install from source, Steam recognition and launching, plugins
with Python backends, the application launcher (which opens programs on the main screen),
quick actions (microphone, stay awake, do not disturb, lock, screenshot), OBS controls, a full-screen OBS view (preview, scenes, sources, audio mixer, studio mode, profiles, statistics), weather, night dimming, device batteries, notifications (opt-in), top programs, calendar (from .ics addresses), audio visualiser, swipeable tile pages, updates from GitHub, and the tar package that carries Qt.
Also built: world clocks, a to-do list, a photo frame, system update counts, fan names and the
choice of graphics card, a sound board, GameMode status, Intel graphics clock and an offer to
add missing packages.
Also built: notes, Home Assistant lights, switches and scenes, Steam friends and achievement
counts, and one colour for all lights through OpenRGB. These have only been tried against
stand-in servers, not a real Home Assistant, Steam account or OpenRGB.

Full-screen plugin pages are built (2026-12-31): a plugin's backend says when its game is
there, which page fits, and raises alerts, and `qml/kit` has dials, bars and buttons for the
pages. Tried only with the pretend ship in `examples/plugins/demo-ship`, not by touch. A Star
Citizen plugin is in its own repository (`underdeck-starcitizen`, kept apart from Underdeck), because Cloud
Imperium's licence keeps its telemetry definitions out of a general-purpose product; it has been
tried only against a pretend game. Plugins as loaded libraries (C++) are
put off until one needs to draw what QML cannot.
Plugins can be added from a GitHub release on the Plugins page (2026-12-31). A real download of
the Star Citizen plugin installed correctly; the taps on the page have not been tried by touch.
First-party plugins are listed in the README, each in its own repository. The page has one row
per plugin (2027-01-01); plugins from GitHub are looked at daily when the app checks for its own
updates, and can be removed from the row. The new page has not been tried by touch.
Packages up to 0.1.5 put the dashboard on the screen at position 0,0: the LayerShellQt they are
built with takes the screen from the window, which had no position yet. Fixed in 0.1.6
(2026-12-31). First run now asks which screen to use, with the Edge marked.

Typing and pasting happen in panels on the dashboard itself (2026-12-31), since separate windows
opened underneath it. The dashboard accepts the keyboard (layer-shell "on demand") only while
such a panel is open. Not yet tried on the Edge.

Not built yet:
- No update has been installed from GitHub yet: `v0.1.0` is released, so the next release is
  the first that can be offered to an installed copy.
- Installing by clicking, and its offer to add packages, have not been tried by hand.
- Trying the gasp plugin (`underdeck-gasp`) by touch and against a real show, and publishing it.
- Everything under "Later" other than the above.

## Choices

| Item | Choice |
|---|---|
| Platform | Linux only, Wayland. KDE Plasma first, then other desktops with layer-shell. Not GNOME. |
| Hardware | AMD CPU and GPU supported; NVIDIA GPU experimental |
| Language and UI | C++ and Qt 6 with Qt Quick (QML) |
| Build | CMake |
| Window | LayerShellQt |
| Runs as | the logged-in user, never root |
| Network | assumed to be online; network features are on by default and can be turned off |
| Licence | MIT |

## Who it is for

Mostly AMD machines with MSI or Asus boards, and one MSI board with an NVIDIA card. Not everyone
is technical: installing and first-run setup work by clicking, with no terminal.

## Polish

UI polish is extremely important. A feature is not done until it looks and feels finished.

The aim is to be clearly better than the other Linux dashboards for the Edge, through finish and
media controls rather than the number of widgets.

- One visual language: colours, type, spacing, corners and icons are defined in one place and
  used everywhere.
- Every touch shows a response at once, even when the action takes longer.
- Animations are smooth at the screen's refresh rate and never delay input.
- Every state is designed: loading, nothing playing, no cover, long titles, a missing reading.
  Hiding a reading leaves no hole in the layout.
- Both orientations are laid out on purpose, and each is checked on the real screen.
- Text and graphs are sharp at any scaling and readable from a normal sitting distance.
- The look is agreed from mock-ups before the widgets are built.
- Polish must not cost the games: CPU and GPU use stay low, and are measured.

## Customisation

The user can choose anything and everything about how it looks. A style (Aurora, Cockpit,
Paper) is only a saved set of these settings: all three ship, and any part of one can be
changed or mixed.

- Background: a colour, a gradient, the cover art, or their own picture, animation, video or
  slideshow, with fit, position, blur and darkening; one for each orientation. Video pauses
  while a full-screen game runs.
- Colours: accent, text, cards and graphs. Text stays readable unless the user chooses
  otherwise, and one button restores the defaults.
- Fonts and corner shape.
- Transparency of everything, each part set on its own: background, panels, cards, buttons,
  sliders, cover art, text, graphs. A see-through background shows the desktop wallpaper.
  The way into the settings always stays visible.
- Layout: every part can be moved, resized or hidden, separately for each orientation.
- Clock format, units, and what each panel shows.
- Looks can be saved, and shared with friends as a file. A look is data only: it cannot run
  anything or fetch from the network.
- Changes show at once, with no typing needed. Settings survive updates.

## Distributions and install

- Arch, Fedora and openSUSE Tumbleweed are the targets. Another mainstream distribution is
  fine if the package runs on it.
- A tar package that installs for the current user, under `~/.local`. Extract it and run the
  installer by clicking; it adds the menu entry and, if wanted, autostart. It can also remove
  everything it added.
- One shell script, `underdeck.sh`, installs, updates and uninstalls, and builds, runs and
  tests from a source checkout. The in-app update uses the same script.
- No sudo unless a step really needs it. The app needs none. The installer asks only to add
  a missing system package; the optional
  motherboard fan driver does.
- One package for all distributions (proposed): it carries its own Qt and LayerShellQt, and is
  built on the oldest system it has to run on.
- Updates come from GitHub releases and are offered in the app; see below.
- Every release is tested on all three targets.

## Desktops

- Nothing outside one small part of `src/app/` depends on the desktop.
- KDE Plasma is developed and tested first. Hyprland, Sway, niri and COSMIC use the same
  layer-shell window and are untested until someone tries them.
- Where the desktop has no way for us to assign touch to the screen, the app shows how.
- Without a system tray, the hidden dashboard is brought back by starting it again.
- GNOME has no layer-shell and is not supported. X11 is not supported.

## Updates

- The app checks GitHub releases at start and once a day. The check can be turned off.
- A newer version is shown on the dashboard with what changed. Nothing is downloaded or
  installed until it is accepted; "later" is always an option. It takes no focus.
- Accepting downloads it, installs it under `~/.local` and restarts the dashboard. No sudo.
  Settings are kept.
- Releases are published by CI from a version tag. The download must match the checksum
  published with it.
- A new version is installed only if it starts. The ten newest versions are kept, and
  `underdeck.sh rollback` goes back one. GitHub keeps ten releases and ten builds.
- With no network, the app works as usual and checks again later.

## Screen and window

- 2560x720 horizontal and 720x2560 vertical, with a layout for each. It switches when the
  screen's rotation changes in the desktop's settings.
- On other screens, the panels reflow to fit instead of being stretched.
- Touch targets are at least 10 mm, worked out from the screen's physical size and scaling
  (about 72 px on the Edge at 100%).
- A tap must not take keyboard focus from the program in use (layer-shell keyboard
  interactivity "none").
- The dashboard owns its screen: other windows stay off it. It can be hidden from a button on
  the dashboard and brought back from a tray icon.
- If the screen goes away (monitor sleep, unplugging, a KVM switch), the app waits for it and
  returns there. It does not move to another screen.

## First version

### Finding the screen
1. Pick the Edge by its display identity (EDID), not by connector name. If there is no Edge,
   ask which screen to use and remember it.
2. The Edge's touchscreen (USB `27c0:0859`) is not matched to its display on its own. The
   installer assigns it, and so does the app if an Edge appears later. A later change by the
   user is left alone.

### Media
Media controls are a priority: they stay on screen in both layouts, unless the user turns the
media player off (Customise, Panels). The volume bar stays and the tiles take the room.

- Players through MPRIS over D-Bus: cover, title, artist, play, pause, next, previous, seek
  and player volume.
- It follows whichever player is playing. Tap to choose another. A padlock beside the players
  keeps one shown, whatever else starts; while that program is closed the others are followed.
- System volume and mute through PipeWire.
- Some players give the cover as a web address. Fetching it and checking for updates are the only
  network uses so far. When turned off or unavailable, a placeholder is shown.

### System monitor

| Reading | Source | Note |
|---|---|---|
| CPU load per core, clock | `/proc/stat`, cpufreq | |
| CPU temperature | hwmon (`k10temp`, `coretemp`) | |
| AMD GPU load, VRAM, temperature, power, fan, clock | DRM sysfs, hwmon `amdgpu` | |
| NVIDIA GPU | NVML, loaded at run time if present | experimental: tested by a friend |
| RAM and swap | `/proc/meminfo` | |
| Disk space and throughput | `QStorageInfo`, `/proc/diskstats` | |
| Drive temperature | hwmon `nvme` | |
| Network throughput | `/sys/class/net` | |
| Motherboard fans | hwmon | only what the system exposes; can be renamed |

- One sample a second, with a few minutes of history graphs. Nothing is written to disk.
- A reading that is not available is hidden, never shown as zero.
- With more than one GPU, the discrete card is shown by default. It can be changed.
- CPU power is left out. Reading it needs root by default, and that was restricted on purpose
  (it can leak information between programs).
- Underdeck never installs or loads drivers. Motherboard fans need one for the board's sensor
  chip; how to get it on MSI boards is documented as an optional step.

### Clock
Time and date.

## Built 2026-12-31: shortcuts, audio devices, downloads, power, storage
Five more tiles, off until turned on. Tried in screenshots and unit tests only: not by touch,
and the power buttons have not been pressed. Three shortcut pads rather than any number, so
each is an ordinary tile. No key presses into other programs, which Wayland does not allow
in one way that works everywhere.

The finer OBS controls (2026-12-31) are a second page of the OBS view (`src/obs/tools` and
`src/obs/shortcuts`): filters, media, text, browser reload, hotkeys, monitoring, sync offset,
screenshots, file splitting, chapters, transition time, the studio fader, and a scene per game.

A landscape screen less than 2.4 times as wide as it is tall, such as the Steam Deck's 1280x800,
gets its own `deck` shape (2026-12-31): a 1600x1000 canvas, media on the left, tiles on the right,
and views in fewer columns. It is for Desktop Mode beside a game on an external monitor. It has
been checked with `--preview 1280x800` only; installing on SteamOS is untested.

The RGB card also lists OpenRGB's saved profiles and the devices' own effects (2026-12-31,
`src/rgb`). An effect is sent back exactly as the device described it. Profiles need a server
with protocol version 2; colours and effects work with older ones. Only tried against a stand-in.

Twitch is built in (2026-12-31, `src/twitch`), beside OBS, at the owner's choice over a plugin.
Sign-in is the device code flow with a public client id and no secret; the refresh token is kept
in the accounts file. EventSub over a WebSocket brings chat and alerts. The view has four tabs: Live, Engage,
Moderate and Channel. Twitch lets an app change only the channel point rewards it made. Chat shows
emotes and badges, only from Twitch's own address and with everything typed escaped. A channel
the user moderates can be picked, which offers only what a moderator may do. The stream key is
never asked for.

The Twitch viewer (2027-01-01) plays Twitch's own player, the only one its developer agreement
allows, in Qt WebEngine. The engine is too large for the package, so each release carries it as a
separate download (`packaging/webengine.sh`), tied to the Qt version, checked against SHA256SUMS,
and loaded from the user's data folder at the next start. A start that crashes with it leaves it
out. The player's sign-in is Twitch's own page in a kept profile; chat uses the native chat. A new
scope, `user:read:follows`, means signing in once more. YouTube was left out (the owner's choice):
Google often refuses sign-in from embedded browsers.

The keyboard and touchpad are a tile (2026-12-31). They go through the desktop's remote control
portal (`src/input`), so no root is needed, the user is asked once, and the session is closed
with the view. Key labels come from the user's own layout, and the first layout only. Not yet
built: a second route for desktops without the portal, such as Sway and Hyprland.

Screen brightness is a tile (2026-12-31), through KDE's brightness service or `ddcutil`. A
change through KDE was checked on the Edge; the `ddcutil` route only as far as reading.

Also built the same day: the user picks which drive the Disk card shows; the updates tile opens
Arch Control or Discover when updates wait; and one text-size setting (85 to 145 %) scales
every size of text, held back where a tile has no more height. Large text has only been checked
on the wide dashboard in screenshots.

## Roadmap

- **Game detection (built, 2026-12-31):** Windows games run by Wine or Proton are recognised
  outside Steam too (`src/games/wine`): a program that is not Wine's own and no launcher or
  helper, with a 3D library loaded and at least 200 MB in memory. A plugin's manifest can name
  its game's programs, which comes first and works for any game. The
  detection has been tried on a running Warframe (GE-Proton, no Steam), which it named correctly.
- **Warframe plugin:** its own repository, `underdeck-warframe`, with its own styling and none
  of the game's art. Not to be started until the owner is ready to play and test it. First,
  public world data: cycle timers, fissures, sortie and archon hunt, Nightwave, Baro Ki'Teer,
  alerts and invasions, and prices from warframe.market. Perhaps later, events from the game's
  `EE.log`, which first needs a log from a session with missions in it.

Cockpit is the default style (the owner, 2026-12-31). Themes (`themes/`, 2026-12-31) set colours,
background and shape; they never change the style or the layout. The Ambient style is a fourth layout: a big clock and the music, with no tiles.

## Later
The aim is as many features as fit, without giving up polish: each is a widget that can be
turned off, costs nothing while off, and ships only when it is finished.

- **Sound:** per-app volume, output switching, microphone mute, audio visualiser, sound board.
- **Friends:** Discord voice panel, text chat.
- **Actions:** app launcher that works on any desktop (from the standard `.desktop` files),
  lock, do not disturb, keep awake, screenshot, OBS controls (through its WebSocket server).
- **Information:** notifications, calendar, weather, world clocks, pending updates, top
  processes, controller and mouse batteries, frame rate of the running game.
- **Tools:** notes, to-do list. The owner does not want a timer.
- **Devices:** brightness of the Edge, RGB lights (OpenRGB), Home Assistant.
- **Broadcasting:** a page that runs a show on `gaspd`, the gasp streaming daemon. On the back
  burner while gasp is rewritten in C++ and Qt, with its API in the daemon. Not to be started
  until the owner asks; see [the plan](gasp-controller.md).
- **Screen:** photo frame, dimming by schedule.
- **More hardware:** Intel GPUs.

The Discord voice panel is limited by Discord to approved apps or a tester list of up to 50, so
a small test of the sign-in comes first. Still to check: whether friends can share one app
without its secret being handed out. What text chat connects to is not defined. Features that
need an account or key wait until the user adds it.

## Games and Steam

A panel shows what is being played: name, artwork and how long it has been running.

- **Recognising a game** (proposed): Steam's running games first, then games registered with
  GameMode, which covers some launched by Heroic or Lutris. The user can add any other program
  by hand. Whatever is not recognised is left out, never guessed.
- **Steam, without the network:** names and artwork from the local library, recently played
  games, and a tap to launch one.
- **Steam, with the network:** friends who are online and what they play, and achievements.
  On once the user adds their own Steam Web API key.
- Knowing that a game is running is also used to pause video backgrounds.

## Plugins

Users can write their own widgets and integrations.

- A plugin is a folder under the user's data directory, with a manifest (name, version, the
  plugin API it needs, its settings) and either or both of:
  - a QML widget, for what it shows
  - a helper program in any language, exchanging JSON lines with the app, for what it connects to
- **Python is supported first-class for helpers.** Underdeck ships a small Python module that
  handles the messages, so a backend only declares the values it offers and the actions it
  takes. It uses the system's `python3`, in its own process.
- A Python plugin that needs packages lists them in `requirements.txt`. They are installed into
  a private environment for that plugin, after asking. No sudo.
- Settings a plugin declares appear in Customise, and its widgets follow the user's look and
  can be moved and resized like built-in ones.
- A plugin is off until the user turns it on. **It runs with the user's full rights**: there is
  no sandbox, and the app says so before turning it on. A shared look cannot install or enable
  one.
- A helper that fails or hangs is stopped and reported, and the dashboard carries on. A faulty
  QML widget can still take the app down, so after a crash it starts with plugins off.
- The API is versioned and documented, with an example plugin.
- Built-in widgets use the same boundary from the start. The API is published once media and
  the system monitor have proved it.

## Dependencies

- `lm_sensors` (libsensors) for temperatures and fans, including the user's own sensor names
  and settings.
- FFmpeg, through Qt Multimedia, for video backgrounds.
- Others as features need them.
- The package carries what it can. The installer names anything missing from the system and
  offers to install it; that is one of the few steps that asks for sudo.

## Layout of the source

```
src/app/        start-up, window, screen choice, settings
src/sensors/    one reader per source
src/media/      MPRIS and volume
qml/            layouts and widgets
tests/          readers tested against copies of sysfs and proc files
docs/
```

Temperatures and fans are read through libsensors, behind an interface that tests can fake.
Other readers take the filesystem root as a parameter. Tests run without the hardware.

## Order of work
1. A window on the Edge that takes taps without taking focus. This is the riskiest part, so
   it is proven first, on the development machine and early on the NVIDIA machine.
2. Mock-ups of both layouts and the visual language, for review.
3. Media.
4. System monitor.
5. Clock, settings, install and updates.
6. Discord sign-in test, then the voice panel.

Step 1 passes when, with touch assigned to the Edge, tapping the dashboard:

- does not interrupt typing in an editor
- does not minimise a full-screen game or take its input
- leaves an open menu on the main screen open
- does not move the mouse pointer
- does not make newly started programs open on the Edge
