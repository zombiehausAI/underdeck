# Underdeck

A touch dashboard for Linux on a second screen, made for the Corsair Xeneon Edge: media
controls, system stats, your Steam games, and plugins. Built with C++ and Qt 6.

Early software. It is tested on one machine: Arch Linux, KDE Plasma on Wayland, AMD CPU and
GPU. NVIDIA readings are untested, and so are other desktops and distributions.

## Build and install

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

[MIT](LICENSE)
