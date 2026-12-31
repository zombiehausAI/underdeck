"""The Python side of an Underdeck plugin.

    import underdeck

    plugin = underdeck.Plugin()

    @plugin.value("jobs", every=5)
    def jobs():
        return 3

    @plugin.action("clear")
    def clear():
        ...

    plugin.run()

The widget reads plugin.values.jobs and calls plugin.action("clear"). An action called with
a second argument, plugin.action("press", "eject"), gets it as its only parameter.

A plugin with full-screen pages also says when its game is there, with plugin.game(True),
which page suits it, with plugin.page("flight"), and may raise plugin.alert(...). These and
send() may be called from any thread.
Print nothing to standard output yourself; use standard error for messages.
"""

import json
import select
import sys
import threading
import time
import traceback


class Plugin:
    def __init__(self):
        self._values = {}
        self._actions = {}
        self._writing = threading.Lock()
        self.settings = {}  # what the pages have saved with plugin.save(key, value)
        self._on_settings = []
        self.detected = False  # whether a program named in the manifest is running
        self._on_detected = []

    def value(self, name, every=1.0):
        """Offer a value, worked out again every so many seconds."""
        def register(function):
            self._values[name] = [function, max(0.1, every), 0.0]
            return function
        return register

    def action(self, name):
        """Run this when the widget asks for it."""
        def register(function):
            self._actions[name] = function
            return function
        return register

    def on_settings(self, function):
        """Run this with self.settings at the start and whenever a page saves one."""
        self._on_settings.append(function)
        return function

    def on_detected(self, function):
        """Run this with True or False when the manifest's game starts or stops running."""
        self._on_detected.append(function)
        return function

    def send(self, **values):
        """Push values to the widget now."""
        self._write({"values": values})

    def game(self, running):
        """Say whether the game is there. While it is, the plugin's pages take the screen."""
        self._write({"game": bool(running)})

    def page(self, page):
        """Ask for the page with this id from the manifest."""
        self._write({"page": page})

    def alert(self, name, title, text="", level="info", seconds=None):
        """Show a warning over everything. level is info, warning or critical; a critical
        one stays until cleared or tapped. Calling again with the same name replaces it."""
        alert = {"id": name, "title": title, "text": text, "level": level}
        if seconds is not None:
            alert["seconds"] = seconds
        self._write({"alert": alert})

    def clear_alert(self, name):
        self._write({"alert": {"id": name, "clear": True}})

    def _write(self, message):
        with self._writing:
            print(json.dumps(message), flush=True)

    def run(self):
        pending = b""
        stdin = sys.stdin.buffer.raw
        while True:
            now = time.monotonic()
            for name, entry in self._values.items():
                function, every, due = entry
                if now >= due:
                    entry[2] = now + every
                    self._call(lambda: self.send(**{name: function()}))
            due = min((entry[2] for entry in self._values.values()), default=now + 3600)
            if select.select([stdin], [], [], max(0, due - time.monotonic()))[0]:
                data = stdin.read(4096)
                if not data:
                    return  # the app has gone
                pending += data
                *lines, pending = pending.split(b"\n")
                for line in lines:
                    self._call(lambda: self._handle(line))

    def _handle(self, line):
        message = json.loads(line)
        if "settings" in message:
            self.settings = message["settings"]
            for function in self._on_settings:
                function(self.settings)
        if "detected" in message:
            self.detected = message["detected"]
            for function in self._on_detected:
                function(self.detected)
        action = self._actions.get(message.get("action"))
        if action:
            action(*([message["value"]] if "value" in message else []))
            for entry in self._values.values():
                entry[2] = 0.0  # show the effect at once

    @staticmethod
    def _call(function):
        try:
            function()
        except Exception:  # one failing value must not end the plugin
            traceback.print_exc()
