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

For Python packages, list them in `requirements.txt`. Once the plugin is on, Customise, Plugins
offers to install them into a private `.venv` in the plugin's folder.
