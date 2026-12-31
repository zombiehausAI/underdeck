"""A pretend spaceship, to show full-screen pages, gauges and alerts without any game."""

import math
import time

import underdeck

plugin = underdeck.Plugin()
ship = {"fuel": 0.62, "heat": 35.0, "boost": False, "seated": True, "started": False}
began = time.monotonic()


def wave(period, low, high):
    return low + (high - low) * (0.5 + 0.5 * math.sin((time.monotonic() - began) * 2 * math.pi / period))


@plugin.value("flight", every=0.25)
def flight():
    if not ship["started"]:
        ship["started"] = True
        plugin.game(True)
        plugin.page("flight")
    boost = ship["boost"]
    ship["fuel"] = max(0.0, ship["fuel"] - (0.002 if boost else 0.0003))
    ship["heat"] = min(100.0, max(20.0, ship["heat"] + (1.6 if boost else -0.8)))
    if ship["heat"] > 85:
        plugin.alert("heat", "Overheating", "Turn boost off or vent.", "critical")
    else:
        plugin.clear_alert("heat")
    return {
        "speed": wave(23, 90, 240) * (2.2 if boost else 1),
        "throttle": wave(23, 30, 80),
        "fuel": ship["fuel"],
        "heat": ship["heat"],
        "boost": boost,
        "shields": [wave(11, 0.5, 1), wave(17, 0.3, 0.9), wave(13, 0.1, 0.8), wave(19, 0.6, 1)],
    }


@plugin.action("boost")
def boost():
    ship["boost"] = not ship["boost"]


@plugin.action("vent")
def vent():
    ship["heat"] = 20.0
    plugin.alert("vent", "Heat vented", level="info", seconds=4)


@plugin.action("refuel")
def refuel():
    ship["fuel"] = 1.0


@plugin.action("seat")
def seat():
    ship["seated"] = not ship["seated"]
    plugin.page("flight" if ship["seated"] else "foot")


@plugin.action("eject")
def eject():
    plugin.alert("eject", "Ejected", "Only pretend.", "warning", 6)
    ship["seated"] = False
    plugin.page("foot")


plugin.run()
