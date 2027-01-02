<img src="icons/underdeck.svg" width="96" alt="">

# Underdeck

[![Build](https://img.shields.io/github/actions/workflow/status/zombiehausAI/underdeck/package.yml?branch=main&label=main%20build&logo=github)](https://github.com/zombiehausAI/underdeck/actions/workflows/package.yml?query=branch%3Amain)
[![Release](https://img.shields.io/github/v/release/zombiehausAI/underdeck?color=blue&label=release)](https://github.com/zombiehausAI/underdeck/releases)
[![Platform](https://img.shields.io/badge/Platform-Linux-FCC624?logo=linux&logoColor=black)](#install)
[![Qt](https://img.shields.io/badge/Qt-6.8%2B-41CD52?logo=qt&logoColor=white)](#build-from-source)
[![License](https://img.shields.io/badge/License-MIT-green)](LICENSE)
[![Ko-fi](https://img.shields.io/badge/Ko--fi-Support-FF5E5B?logo=ko-fi&logoColor=white)](https://ko-fi.com/zombiehaus)

<a href="https://github.com/zombiehausAI/underdeck/releases/latest">
  <img src="https://img.shields.io/badge/Download-Latest%20Release-0078D4?style=for-the-badge&logo=linux&logoColor=white" alt="Download latest release" />
</a>
<a href="https://github.com/zombiehausAI/underdeck/releases/latest">
  <img src="https://img.shields.io/badge/Download-Portable%20(.tar.gz)-238636?style=for-the-badge&logo=archive&logoColor=white" alt="Download tar.gz" />
</a>
<a href="https://github.com/zombiehausAI/underdeck/actions/workflows/package.yml">
  <img src="https://img.shields.io/badge/Build-tar.gz-D97706?style=for-the-badge&logo=github&logoColor=white" alt="CI builds" />
</a>

A touch dashboard for Linux on a second screen, made for the Corsair Xeneon Edge: media
controls, system stats, your Steam games, and plugins. Built with C++ and Qt 6.

**Website:** [underdeck.app](https://underdeck.app), with install help and the docs.

![The Underdeck dashboard on a Xeneon Edge in the Cockpit style: CPU and GPU dials, media controls with cover art, and cards for video memory, memory, network, storage, notifications, a visualiser, updates, notes, shortcuts, audio devices and screen brightness](docs/screenshot.png)

> [!NOTE]
> **Project Context & Disclaimer**:
> - **Early software**: It is tested on one machine: Arch Linux, KDE Plasma on Wayland, AMD CPU and GPU. NVIDIA readings are untested, and so are other desktops and distributions.
> - **Not an official product**: Underdeck is not made or endorsed by Corsair, Elgato, the OBS Project or Valve. All product names and trademarks belong to their owners.
> - **Solo Developer Side Project**: Underdeck is an independent side project created and maintained by a single developer. Due to full-time work and outside commitments, I'm unable to dedicate full-time hours to it. Updates, bug fixes, and maintenance happen as personal time permits. Your patience and understanding are greatly appreciated!
> - **Use at Your Own Risk**: Plugins are programs that run with your user's permissions, so read one before you add it. Underdeck can also start and end recordings and streams in OBS.
> - **AI-Assisted Development**: This application, all first-party plugins, and their documentation were created with AI assistance. In the spirit of complete transparency: if you prefer not to use AI-assisted code, please feel free to pass on this project.

## First-party plugins
Made by the same author, each in its own repository. More games, and applications, are planned.

| Plugin | What it gives you | Repository |
|---|---|---|
| Star Citizen | A cockpit panel while the game runs: readouts, alarms and buttons | [underdeck-starcitizen](https://github.com/zombiehausAI/underdeck-starcitizen) |
| gasp | Run a gasp broadcast: on air, microphone, music, chat, sound and stations | [underdeck-gasp](https://github.com/zombiehausAI/underdeck-gasp) |
| Elite Dangerous (early) | Flight status, route, cargo, missions, session takings and alarms | [underdeck-elite](https://github.com/zombiehausAI/underdeck-elite) |
| Driving dashboard (early) | Gear, revs, speed and lap times for Forza; a cluster for BeamNG | [underdeck-drive](https://github.com/zombiehausAI/underdeck-drive) |
| Guild Wars 2 (early) | Fight numbers from arcdps, dailies, wiki lookup and trading post prices | [underdeck-gw2](https://github.com/zombiehausAI/underdeck-gw2) |
| Tobii eye tracker (early) | Set up and calibrate a Tobii Eye Tracker 5 for games, from the deck | [underdeck-tobii](https://github.com/zombiehausAI/underdeck-tobii) |
| Dreamlight Valley (early, no release yet) | Backups, pictures, a daily checklist, critters and the community wiki | [underdeck-valley](https://github.com/zombiehausAI/underdeck-valley) |

Add one under **Customise → Plugins**: tap **Get the Star Citizen screen**, or choose
**Add from GitHub** and type `zombiehausAI/` and the repository's name. The Dreamlight Valley plugin
has no release to add yet: download its repository, run `./install.sh` in it and restart Underdeck.
The Star Citizen plugin is
unofficial: it is neither endorsed nor supported by Roberts Space Industries or Cloud Imperium Games.
The Tobii plugin is a touch screen for [tobii-faithful](https://github.com/SciFi-Bob/tobii-faithful),
SciFi-Bob's superb Linux runtime for the Eye Tracker 5, which does the real work.
The Elite Dangerous plugin is likewise not endorsed or supported by Frontier Developments, nor the
Guild Wars 2 plugin by ArenaNet, the Tobii plugin by Tobii, or the Dreamlight Valley plugin by
Disney or Gameloft. Plugins marked early have had little or no testing against a real
game.

Each plugin has its own row there: on or off, its settings, and apart from those its update and
**Remove**. Plugins added from GitHub are checked for updates once a day, along with the app, and
nothing is installed without asking.

## Install

Download `underdeck-<version>-x86_64.tar.gz` from
[Releases](https://github.com/zombiehausAI/underdeck/releases), unpack it, and open
**Install Underdeck** in the folder (or run `underdeck/underdeck.sh` in a terminal). It installs for your user, with no sudo, and carries its own Qt.
It is built on Debian 13 and started on Arch, Fedora, Tumbleweed, Debian 13 and Ubuntu 24.04 before it is
released. It needs glibc 2.38 or newer.

The app looks for a new version at start and once a day (turn it off under Customise, App)
and asks before installing one. `~/.local/lib/underdeck/current/underdeck.sh rollback` goes
back a version; `uninstall` removes it.

## Build from source

Needs Qt 6.8 or newer (base, declarative, websockets, and multimedia for video backgrounds),
LayerShellQt, lm_sensors, libpulse, libxkbcommon, the Wayland client library, CMake, a C++20 compiler and Python 3 for plugins.

```
./underdeck.sh check        # what is missing
./underdeck.sh run          # build and try it
./underdeck.sh install      # install for your user, no sudo
./underdeck.sh uninstall    # remove it (--purge also removes settings)
```

The first start asks which screen to use, with a connected Edge marked; change it later under
Customise, App.

On KDE, installing assigns a connected Edge's touchscreen to the Edge;
`./underdeck.sh touch undo` reverses it.

## Using it

- **Customise:** six ready-made colour themes, four styles (Cockpit unless you pick another; **Ambient** is a big clock and the music), background (your own picture or video), colours, transparency,
  fonts and text size, and moving or resizing every part.
- **Shortcuts:** three pads of your own buttons. Each has a name, an icon and a colour, and
  opens a program or web page, runs a command, waits, or several of those in turn. They are
  kept in their own file and are never part of a saved look. Buttons cannot send key presses
  into a game.
- **Audio devices:** switch speakers or microphone in one tap, with a live level while the
  panel is open.
- **Steam downloads:** what is downloading or waiting, with speed and time left. It follows
  what Steam writes down, which lags the Steam window.
- **Storage:** every drive's filesystems, how full each is and the drive's temperature. Tap
  one to put it on the Disk card instead of `/` (also under Customise, Sensors).
- **More OBS controls:** filters, media, on-screen text, browser source reload, any OBS hotkey,
  sound monitoring and delay, screenshots, and a scene for each game.
- **Typing by touch:** a keyboard appears under any panel that asks you to type.
- **Twitch:** your chat with moderation, follows, subs and raids as they happen, clips, stream
  markers, raids, polls, predictions, channel point rewards, AutoMod and bans, ads, chat rules,
  the schedule, and the stream's title, category and tags, with emotes and badges in chat. You can
  also moderate channels where you are a moderator. You sign in with a code on Twitch's own site.
- **Twitch viewer:** watch a live channel in Twitch's own player, on the whole screen with its chat
  beside it, or in a card that is big enough. Pick from who you follow or type a name. The player
  is an extra download of about 110 MB that you add from the card, and it can be removed again. Turn
  the card on under Customise, Panels.
- **Keyboard and touchpad:** type and point on your computer from the dashboard. Your desktop
  asks you to allow it, and it needs a desktop that offers remote control to apps, as KDE does.
- **Screen brightness:** the backlight of the screen the dashboard is on, never below 10 %.
  It uses KDE's brightness control, or `ddcutil` on other desktops, if your user may reach the
  screen with it.
- **Power:** sleep, restart, shut down and log out. Each has to be held.
- **Volume for every program:** the mixer button beside the system volume opens a fader and a
  mute button for each program that is making sound.
- **Launch:** your games and your installed applications, with favourites first. The games
  are your recently played Steam games, then other programs filed as games (Heroic and Lutris
  shortcuts, for example); **Mark games** under Apps adds or removes any program. What you start opens on your main screen, not the Edge (KDE, Sway and
  Hyprland). A running game appears among the stats.
- **More tiles**, off until you turn them on under Customise, Panels: **Top programs** (what
  is working the processor), **Visualiser** (the music as bars, mirrored bars, lights,
  a wave, a pulse or a ring, taken from your speakers' output, not the microphone; tap it to
  change the style or give it the whole screen) and **Calendar**. For the calendar, tap the tile, **Add
  calendar**, and paste the private .ics address from Google, Outlook or another service; it is
  kept in your Underdeck settings file and fetched every 15 minutes.
  Also **World clocks** (tap the tile to choose places), a **To-do list** (tap to tick things
  off; adding opens a small window on your main screen) and a **Photo frame** (tap, then tap
  any picture to show its whole folder).
  **System updates** counts the packages and Flatpaks waiting; it never installs anything
  itself. With updates waiting, a tap opens Arch Control or KDE Discover, whichever you have;
  otherwise a tap (or a long press) checks again. With the update checker from
  [arch-installer](https://github.com/zombiehausAI/arch-installer), the tile also shows the
  AUR updates, Arch news and helper command updates it last found.
  A **Sound board** plays the sounds in a folder you choose, through your speakers or headset
  (not into your microphone). While a game uses GameMode, the game tile says so.
- **Notes:** a tile of your own notes; tap to write in a window on your main screen.
- **Home Assistant:** turn the tile on, tap it, and paste your server's address and a
  long-lived access token (from your Home Assistant profile). Then choose which lights,
  switches and scenes to show. Over plain `http`, the token can be read by others on your
  network.
- **Steam friends:** the tile asks for your own
  [Steam Web API key](https://steamcommunity.com/dev/apikey), then shows who is online and
  what they play. The game tile also gets your achievement count.
- **RGB lights:** one colour, or off, for every light [OpenRGB](https://openrgb.org) knows.
  **More** lists your saved OpenRGB profiles and the effects your devices have. OpenRGB has to be
  running with its SDK server turned on.
- Keys and tokens are kept in `~/.config/underdeck/accounts.conf`, which only you can read.
  They are never part of a saved look.
- **Sensors:** under Customise, Sensors, choose which graphics card to show and give your
  fans names.
- **Notifications:** turn them on under Customise, Extras, to see the latest on a tile and tap
  for the rest. Your desktop still handles them as before; Underdeck keeps them only while it
  runs and writes none to disk. Needs `busctl`, which comes with systemd.
- **Batteries:** the charge left in wireless controllers, mice, keyboards and headsets, red
  when low. The tile appears when a device reports one.
- **Quick actions:** mute the microphone, keep the screen awake, do not disturb, lock, and
  take a screenshot.
- **OBS:** record, stream and change scene while OBS is running, and save clips: OBS
  keeps the last 30 seconds to 10 minutes, and a tap on Clip saves them (hold to change). Turn on its WebSocket
  server once (Tools, WebSocket Server Settings); Underdeck reads the password itself.
- **The OBS view:** the **OBS** button, shown while OBS is connected, fills the screen with a
  preview, scenes, the sources in a scene (tap to show or hide), an audio mixer with level
  meters, record and pause, stream, clips, the virtual camera, studio mode and transitions,
  profiles, scene collections, and frame rate, CPU, dropped frames and disk space. Adding or
  editing scenes, sources and filters is still done in OBS itself.
- **Pages:** up to three pages of tiles. To make one, move a tile onto it: under Customise,
  Panels, each tap on a tile's name (stats, plugins, OBS, quick actions) moves it from page 1
  to 2, to 3, to hidden and back to 1. A page exists only while something is on it. Change
  page by swiping across the tiles or tapping the dots. Cover art and the media controls are
  not tiles; they are set separately. **Media player** there turns them all off at once, and the
  tiles take their room; the volume bar stays.
- **Locking the player:** the padlock beside the player names keeps that one shown, so a video
  starting in the browser does not take over from your music. Tap it again to let go.
- **Game screens:** a plugin can bring full-screen pages with dials, warnings and buttons,
  which take over the screen when its game starts. You pick the widgets you want there too
  (media, OBS, stats, any tile), and the plugin lays them out.
  `examples/plugins/demo-ship` is a pretend one.
- **More than one screen:** under **Customise**, pick extra **Game screens**. While a game has the
  dashboard they show its other pages, each tapped to the one you want there, and the rest of the
  time they are your desktop's. A second touchscreen is matched to its screen in your desktop's
  own settings.
- **Add plugins from GitHub:** type `owner/name` on the Plugins page, or tap for the
  [Star Citizen screen](https://github.com/zombiehausAI/underdeck-starcitizen) (its own project).
- **Now playing:** games started by Steam, and Windows games run by Wine or Proton from anywhere
  else. A plugin can name its own game's programs.
- **Weather** beside the date, for a town you choose (Open-Meteo), and **night dimming**
  between hours you set.
- **First run:** a window asks which screen to use, with a connected Edge marked.
- **Other screen shapes:** wide strips like the Edge, tall ones, and ordinary landscape
  screens each get their own layout. That includes a Steam Deck's 1280x800, for keeping the
  controls on the Deck while the game is on another monitor. This is for Desktop Mode, and has
  not yet been tried on a Deck.
- **Hide:** frees the screen. Use the tray icon, or start Underdeck again, to bring it back.

[Writing a plugin](docs/plugins.md) · [Design](docs/design.md)

## Support

If Underdeck is useful to you, consider supporting development:

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/zombiehaus)

## Licence

[MIT](LICENSE). The release packages also carry libraries under their own licences, listed
in the package's `licences` folder.

## Releasing

Raise the version in `CMakeLists.txt`, commit, tag `v<version>` and push the tag. CI builds
the package, tries it and publishes the release, and installed copies offer it. Five releases and ten builds and installed versions are kept.
