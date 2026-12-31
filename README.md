<img src="icons/underdeck.svg" width="96" alt="">

# Underdeck

A touch dashboard for Linux on a second screen, made for the Corsair Xeneon Edge: media
controls, system stats, your Steam games, and plugins. Built with C++ and Qt 6.

Early software. It is tested on one machine: Arch Linux, KDE Plasma on Wayland, AMD CPU and
GPU. NVIDIA readings are untested, and so are other desktops and distributions.

## Install

Download `underdeck-<version>-x86_64.tar.gz` from
[Releases](https://github.com/zombiehausAI/underdeck/releases), unpack it, and run
`underdeck/underdeck.sh`. It installs for your user, with no sudo, and carries its own Qt.
It is built on Debian 13 and started on Arch, Fedora, Tumbleweed, Debian 13 and Ubuntu 24.04 before it is
released. It needs glibc 2.38 or newer.

The app looks for a new version at start and once a day (turn it off under Customise, App)
and asks before installing one. `~/.local/lib/underdeck/current/underdeck.sh rollback` goes
back a version; `uninstall` removes it.

## Build from source

Needs Qt 6.8 or newer (base, declarative, and multimedia for video backgrounds),
LayerShellQt, lm_sensors, libpulse, CMake, a C++20 compiler and Python 3 for plugins.

```
./underdeck.sh check        # what is missing
./underdeck.sh run          # build and try it
./underdeck.sh install      # install for your user, no sudo
./underdeck.sh uninstall    # remove it (--purge also removes settings)
```

On KDE, installing assigns a connected Edge's touchscreen to the Edge;
`./underdeck.sh touch undo` reverses it.

## Using it

- **Customise:** style, background (your own picture or video), colours, transparency,
  fonts, and moving or resizing every part.
- **Games:** your recently played Steam games. A running game appears among the stats.
- **First run:** without an Edge, a window asks which screen to use.
- **Hide:** frees the screen. Use the tray icon, or start Underdeck again, to bring it back.

[Writing a plugin](docs/plugins.md) · [Design](docs/design.md)

## Licence

[MIT](LICENSE). The release packages also carry libraries under their own licences, listed
in the package's `licences` folder.

## Releasing

Raise the version in `CMakeLists.txt`, commit, tag `v<version>` and push the tag. CI builds
the package, tries it and publishes the release, and installed copies offer it. Ten releases, builds and installed versions are kept.
