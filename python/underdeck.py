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

The widget reads plugin.values.jobs and calls plugin.action("clear").
Print nothing to standard output yourself; use standard error for messages.
"""

import json
import select
import sys
import time
import traceback


class Plugin:
    def __init__(self):
        self._values = {}
        self._actions = {}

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

    def send(self, **values):
        """Push values to the widget now."""
        print(json.dumps({"values": values}), flush=True)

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
        action = self._actions.get(json.loads(line).get("action"))
        if action:
            action()
            for entry in self._values.values():
                entry[2] = 0.0  # show the effect at once

    @staticmethod
    def _call(function):
        try:
            function()
        except Exception:  # one failing value must not end the plugin
            traceback.print_exc()
