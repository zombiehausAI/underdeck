import QtQuick

// Everything else OBS will let an app do, in panels.
Columns {
    id: page

    required property Theme theme
    required property var form
    required property var picker

    readonly property var monitors: ["Off", "Only me", "Me and stream"]

    count: 6

    component Panel_: ActionList {
        theme: page.theme
        width: page.cellWidth
        height: page.cellHeight
    }

    Panel_ {
        title: "Filters"
        empty: "No source has a filter"
        rows: obsTools.filters.map(f => ({ name: f.name, detail: f.source + (f.on ? ", on" : ", off"),
                                           actions: [f.on ? "Turn off" : "Turn on"] }))
        onPicked: row => {
            const filter = obsTools.filters[row];
            obsTools.setFilter(filter.source, filter.name, !filter.on);
        }
    }

    Panel_ {
        title: "Media"
        empty: "No videos or sound clips"
        rows: obsTools.media.map(m => ({ name: m.name, detail: m.playing ? "Playing" : "",
                                         actions: [m.playing ? "Pause" : "Play", "Restart", "Stop"] }))
        onPicked: (row, action) => obsTools.control(obsTools.media[row].name, action.toUpperCase())
    }

    Panel_ {
        title: "Text and web"
        empty: "No text or browser sources"
        rows: obsTools.texts.map(t => ({ name: t.name, detail: t.text, actions: ["Change"] }))
            .concat(obsTools.browsers.map(b => ({ name: b, detail: "Browser source", actions: ["Reload"] })))
        onPicked: (row, action) => {
            if (action === "Reload") {
                obsTools.reload(obsTools.browsers[row - obsTools.texts.length]);
                return;
            }
            const text = obsTools.texts[row];
            page.form.open(text.name, ["Text on screen"], [], "Change", values => {
                obsTools.setText(text.name, values[0]);
                return true;
            }, text.text);
        }
    }

    Panel_ {
        title: "Hotkeys"
        empty: "Add anything OBS has a hotkey for"
        buttons: ["Add"]
        careful: ["Remove"]
        rows: obsShortcuts.chosen.map(k => ({ name: k.label, actions: ["Press", "Remove"] }))
        onPicked: (row, action) => {
            const key = obsShortcuts.chosen[row];
            if (action === "Press")
                obsShortcuts.trigger(key.name);
            else
                obsShortcuts.remove(key.name);
        }
        onPressed: page.picker.ask(obsShortcuts.offered.map(k => ({ name: k.name, label: k.label, current: false })),
                                   name => obsShortcuts.add(name))
    }

    Panel_ {
        title: "Sound"
        empty: "No sound sources"
        rows: obsTools.sounds.map(s => ({
            name: s.name,
            detail: "Heard by: " + page.monitors[s.monitor].toLowerCase() + ", delay " + s.offset + " ms",
            actions: ["Listen", "-50 ms", "+50 ms"]
        }))
        onPicked: (row, action) => {
            const sound = obsTools.sounds[row];
            if (action === "Listen")
                obsTools.setMonitor(sound.name, (sound.monitor + 1) % 3);
            else
                obsTools.setOffset(sound.name, sound.offset + (action === "-50 ms" ? -50 : 50));
        }
    }

    Panel_ {
        title: "Recording and scenes"
        empty: ""
        buttons: ["Screenshot", "Scene for a game"].concat(obs.recording ? ["Split file", "Chapter"] : [])
        rows: (obsTools.transitionTime ? [{ name: "Transition takes " + obsTools.transitionTime + " ms",
                                            actions: ["100", "300", "500", "1000"] }] : [])
            .concat(obsShortcuts.rules.map(r => ({ name: r.game || "When no game is running",
                                                   detail: "Shows " + r.scene, actions: ["Forget"] })))
        onPicked: (row, action) => {
            if (action === "Forget")
                obsShortcuts.setRule(obsShortcuts.rules[row - (obsTools.transitionTime ? 1 : 0)].game, "");
            else
                obsTools.setTransitionTime(Number(action));
        }
        onPressed: label => {
            if (label === "Screenshot")
                obsTools.screenshot();
            else if (label === "Split file")
                obsTools.splitRecording();
            else if (label === "Chapter")
                obsTools.chapter("");
            else
                page.chooseGame();
        }
    }

    function chooseGame() {
        const names = [];
        if (games.running.name)
            names.push(games.running.name);
        for (const game of games.recent)
            if (names.indexOf(game.name) < 0)
                names.push(game.name);
        const rows = names.map(n => ({ name: n, label: n, current: false }));
        rows.push({ name: "", label: "When no game is running", current: false });
        picker.ask(rows, game => Qt.callLater(() => picker.ask(
            obs.scenes.map(s => ({ name: s.name, label: "Show " + s.name, current: false })),
            scene => obsShortcuts.setRule(game, scene))));
    }
}
