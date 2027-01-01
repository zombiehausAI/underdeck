# Writing a plugin

A plugin is a folder in `~/.local/share/underdeck/plugins/`. The folder's name is its id:
lowercase letters, digits, `-` and `_`. `examples/plugins/uptime/` is a complete one.

```
manifest.json   {"name": "Uptime", "api": 1, "widget": "Widget.qml", "backend": "backend.py"}
Widget.qml      what it shows (optional)
backend.py      what it connects to (optional)
```

Turn it on under Customise, Plugins. Restart Underdeck after adding a folder.

**A plugin runs with your full rights.** There is no sandbox. Read what you install.

## The widget

The root item declares `property var plugin` and `property var theme`, and Underdeck fills
them in. It can be moved and resized like any other tile.

- `plugin.values.<name>`: the latest value from the backend
- `plugin.action("<name>")`: ask the backend to do something
- `theme.ink`, `theme.dim`, `theme.accent`, `theme.card`, `theme.corner`, `theme.font`:
  the user's look

## The backend

A Python file uses the `underdeck` module that comes with the app; see its docstring in
`python/underdeck.py`. Any other executable works too. It writes one JSON object per line:

    {"values": {"uptime": "3 h 10 min"}}

and reads lines such as `{"action": "tap"}`. It should exit when its input closes.

## Full-screen pages

A plugin for a game can take the whole screen. List its pages in the manifest, twelve at most.
`examples/plugins/demo-ship/` is a pretend spaceship that uses everything below.

    {"name": "My game", "api": 1, "backend": "backend.py",
     "pages": [{"id": "flight", "name": "Flight", "file": "Flight.qml"}]}

A page is a QML file that gets `plugin` and `theme`, like a widget, and has **the whole
screen**: an Edge lying flat is 2560 by 720, standing up 720 by 2560, so allow for any size.

The backend can't be tapped on, so give the user a way out and between pages:

    property bool ownExit: true            // on the page's root
    Kit.ExitButton { theme: page.theme }
    Kit.PageTabs { theme: page.theme; plugin: page.plugin }

A page that does not set `ownExit` gets a small back button in its top left corner; leave
that corner free.

A user can give other screens to game pages. Each shows its own copy of one of your pages and keeps
the tab tapped on it; `plugin.page()` and `plugin.game()` still speak for all of them, but `page()`
turns only the dashboard's screen. There is one backend, so nothing is connected twice. Don't act
from a page just because it was created, as several may be.

## Saying how your game is detected

Name the game's programs in the manifest, and Underdeck watches for them while your plugin is
on. Nothing else is needed: the pages take the screen while one is running.

    "game": {"name": "My game", "processes": ["MyGame.x64.exe"]}

A process is the program's file name, without its folder; case does not matter. A Windows game
under Wine or Proton goes by its `.exe` name, whether Steam, another launcher or a script
started it. Up to eight can be listed. With a `name`, the game also shows on the games card as
being played, and can be given an OBS scene.

The backend is told, too: `@plugin.on_detected` runs a function with `True` or `False`, and the
JSON line is `{"detected": true}`. A game that cannot be told apart by its program can still be
reported by the backend with `plugin.game(True)`.

## Widgets on your screen

The user chooses, under Customise, Plugins, which of Underdeck's parts they want while your
plugin has the screen: media controls, the clock, OBS, any stat or tile, other plugins'
widgets. You decide where, when and how they appear. The manifest suggests a starting set
(`"widgets": ["media"]` if you say nothing), and `plugin.widgets` is the list as it stands.

    Kit.WidgetTray { theme: page.theme; plugin: page.plugin }   // all of them, arranged for you
    Kit.Widget { theme: page.theme; kind: "media" }             // one, exactly where you want it

Please place every widget the user chose somewhere: a tray does that for you. Popups they
open (scene list, mixer, the full OBS view) appear over your page and close back to it.
The one thing always drawn over you is an alert banner.

The backend drives it:

| Python | JSON line | What happens |
|---|---|---|
| `plugin.game(True)` | `{"game": true}` | The pages take the screen. `False` gives it back |
| `plugin.page("flight")` | `{"page": "flight"}` | That page shows. A tapped tab holds until you ask for another |
| `plugin.alert("fuel", "Low fuel", "12% left", "warning")` | `{"alert": {"id": "fuel", ...}}` | A banner over everything |
| `plugin.clear_alert("fuel")` | `{"alert": {"id": "fuel", "clear": true}}` | It goes |

Alert levels are `info`, `warning` and `critical`. Info and warnings go after eight seconds
unless you give `seconds`; a critical one flashes and stays until you clear it or it is tapped.
Raising the same id again replaces it, so it is safe to send on every reading.

These calls may be made from any thread, so a stream from a game can have its own.

The user can tap **‹ Dashboard**, and the pages stay away until the game has gone and come
back. They can also stop a plugin taking the screen at all (Customise, Plugins) and open it
with its button on the dashboard.

`plugin.action("press", "eject")` passes `"eject"` to the action's function.

## Your own look

A page paints whatever it likes: its own background, fonts (`FontLoader`), pictures and
animations. For the kit and the widgets to match, give them your own theme instead of the
user's:

    // MySkin.qml, in your plugin's folder
    import "qrc:/qml/kit" as Kit
    Kit.Skin {
        background: "#0d0a07"
        ink: "#fdf3e7"
        accent: "#ff9f43"
        corner: 10
        font: "Saira"
    }

`ink`, `accent`, `card`, `corner`, `font`, `background`, `warning` and `danger` are the ones
to set. `Kit.Skin` starts clear of the user's choices; pass `theme` instead where you would
rather follow them. A page that sets `ownAlerts: true` draws the alerts itself, from
`pluginScreen.alerts` (each has `plugin`, `id`, `level`, `title`, `text`; put one away with
`pluginScreen.dismiss(plugin, id)`).

## Text size
Users choose how large text is. Multiply your sizes by it, so your screen follows:
`font.pixelSize: 24 * (look.textScale ?? 1)`. The kit's parts already do.

## Settings of your own

`plugin.save("colour", 2)` keeps a value, and `plugin.settings` reads them back, so a plugin can
offer its own themes and options. The backend gets them as `plugin.settings`, and a function
marked `@plugin.on_settings` runs at the start and after every change. They are kept in a file
only the user can read.

For things the user must type or paste, list them in the manifest:

    "settings": [{"key": "passphrase", "label": "Passphrase", "secret": true},
                 {"key": "address", "label": "Address", "hint": "127.0.0.1:2942"}]

The user gets a panel for them under Customise, Plugins, and a page can open the same panel
with `pluginScreen.ask("settings:" + plugin.id)`. It shows `plugin.values.status.text` if you
send one, which is the place to say what is wrong. A secret is never shown again; leaving it
empty keeps the saved one. Don't open windows of your own to ask: they land under the
dashboard.

## Lists that stay put

Every new value makes `plugin.values` a fresh object, so a `Repeater` given a list straight from
it rebuilds its items each time, and a button being held is lost. Give it a count, and let each
item read its own entry:

    model: (page.plugin.values.rows ?? []).length
    delegate: Text { text: (page.plugin.values.rows ?? [])[index]?.label ?? "" }

## Sharing a plugin
Users can add a plugin under **Customise > Plugins > Add from GitHub** by typing `owner/name`.
Underdeck takes the latest release (not a draft or pre-release) and needs one asset in it:

- A `.tar.gz`, `.tgz` or `.zip` holding one folder with your `manifest.json`. The folder's name is
  the plugin's id. With the manifest at the top of the archive instead, the id is the repository's
  name, without a leading `underdeck-`.
- Optionally `SHA256SUMS`, in `sha256sum`'s format. If it is there, the download must match it.

An archive with symbolic links is refused, and a shipped `.venv` is thrown away. Updating replaces
the folder but keeps the user's settings and the packages already installed. Keep nothing of the
user's inside the plugin folder.

## The gauge kit

    import "qrc:/qml/kit" as Kit

Each part is handed a `theme`: the user's, or your own skin.

| Part | For | Main properties |
|---|---|---|
| `Kit.Frame` | A panel with cut corners | `title`, `tone` |
| `Kit.Gauge` | A dial | `value`, `from`, `to`, `label`, `unit`, `warnAt`, `dangerAt`, `lowIsBad` |
| `Kit.SegmentBar` | A level from 0 to 1 | `value`, `label`, `warnBelow`, `warnAbove` |
| `Kit.Heartbeat` | A sweeping heart monitor | `bpm`, `tone`, `seconds`; `kick` to pulse with |
| `Kit.FillIcon` | A shape that fills with liquid | `value` 0 to 1, `shape` (heart, drop, food, tank) or `path`, `label`, `dangerBelow` |
| `Kit.Thermometer` | A temperature | `value`, `from`, `to`, `coldBelow`, `hotAbove`, `label`, `unit` |
| `Kit.ShieldRing` | Four sides of a ship | `levels`: front, right, back, left, each 0 to 1 |
| `Kit.ExitButton` | Back to the dashboard | |
| `Kit.PageTabs` | Your pages | |
| `Kit.Widget` | One of Underdeck's parts | `kind` |
| `Kit.WidgetTray` | All the user's widgets | `spacing` |
| `Kit.PadButton` | A button, `tapped()` | `label`, `active`, `danger`, `holdSeconds` |

For Python packages, list them in `requirements.txt`. Once the plugin is on, Customise, Plugins
offers to install them into a private `.venv` in the plugin's folder.
