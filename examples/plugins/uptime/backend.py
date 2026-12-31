import underdeck

plugin = underdeck.Plugin()
since_reset = 0


@plugin.value("uptime", every=30)
def uptime():
    with open("/proc/uptime") as file:
        minutes = int(float(file.read().split()[0])) // 60
    return f"{minutes // 60} h {minutes % 60} min"


@plugin.value("taps", every=3600)
def taps():
    return since_reset


@plugin.action("tap")
def tap():
    global since_reset
    since_reset += 1


plugin.run()
