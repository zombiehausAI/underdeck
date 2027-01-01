import QtQuick
import "layouts.js" as Layouts

// Any tile by its id, for the dashboard or for a plugin's screen. What it opens is asked for
// through pluginScreen, and the dashboard puts it over whatever is showing.
Item {
    id: host

    required property Theme theme
    required property string kind

    Loader {
        anchors.fill: parent
        sourceComponent: host.kind === "" ? null
            : Layouts.connected.indexOf(host.kind) >= 0 ? connectedTile
            : host.kind.startsWith("plugin-") ? pluginTile
            : ({ game: gameTile, actions: actionsTile, obs: obsTile, batteries: batteryTile,
                notifications: notificationTile, processes: processTile, calendar: calendarTile,
                spectrum: spectrumTile, clocks: clockTile, todo: todoTile, photos: photoTile,
                updates: updatesTile, sounds: soundTile, shortcuts: padTile, shortcuts2: padTile,
                shortcuts3: padTile, audio: audioTile, downloads: downloadTile, power: powerTile,
                drives: driveTile, brightness: brightnessTile,
                remote: remoteTile, twitch: twitchTile, watch: watchTile })[host.kind]
            ?? statTile
    }

    Component {
        id: connectedTile

        ConnectedTile {
            theme: host.theme
            kind: host.kind
            onOpen: kind => pluginScreen.ask("connected:" + kind)
        }
    }
    Component {
        id: statTile

        Tile {
            theme: host.theme
            reading: monitor.readings[host.kind]
            tone: host.theme.tone(host.kind)
        }
    }
    Component {
        id: pluginTile

        PluginTile {
            theme: host.theme
            plugin: plugins.find(host.kind.slice(7))
        }
    }
    Component {
        id: obsTile

        ObsTile {
            theme: host.theme
            onPickScene: pluginScreen.ask("scenes")
            onPickReplay: pluginScreen.ask("replays")
        }
    }
    Component {
        id: notificationTile

        NotificationTile {
            theme: host.theme
            onOpen: pluginScreen.ask("notifications")
        }
    }
    Component {
        id: processTile

        ProcessTile { theme: host.theme }
    }
    Component {
        id: spectrumTile

        SpectrumTile {
            theme: host.theme
            onChoose: pluginScreen.ask("visualiser")
        }
    }
    Component {
        id: calendarTile

        CalendarTile {
            theme: host.theme
            onOpen: pluginScreen.ask("calendar")
        }
    }
    Component {
        id: clockTile

        ClockTile {
            theme: host.theme
            onChoose: pluginScreen.ask("places")
        }
    }
    Component {
        id: todoTile

        TodoTile {
            theme: host.theme
            onOpen: pluginScreen.ask("todo")
        }
    }
    Component {
        id: photoTile

        PhotoTile {
            theme: host.theme
            onOpen: pluginScreen.ask("photos")
        }
    }
    Component {
        id: updatesTile

        UpdatesTile { theme: host.theme }
    }
    Component {
        id: soundTile

        SoundTile {
            theme: host.theme
            onOpen: pluginScreen.ask("sounds")
        }
    }
    Component {
        id: audioTile

        AudioTile {
            theme: host.theme
            onOpen: pluginScreen.ask("audio")
        }
    }
    Component {
        id: downloadTile

        RowsTile {
            theme: host.theme
            source: downloads
            empty: "Nothing is downloading"
            onOpen: pluginScreen.ask("downloads")
        }
    }
    Component {
        id: driveTile

        RowsTile {
            theme: host.theme
            source: drives
            empty: "No drives"
            onOpen: pluginScreen.ask("drives")
        }
    }
    Component {
        id: brightnessTile

        BrightnessTile { theme: host.theme }
    }
    Component {
        id: twitchTile

        TwitchTile {
            theme: host.theme
            onOpen: pluginScreen.ask("twitch")
        }
    }
    Component {
        id: watchTile

        WatchTile {
            theme: host.theme
            onOpen: pluginScreen.ask("watch")
        }
    }
    Component {
        id: remoteTile

        RemoteTile {
            theme: host.theme
            onOpen: pluginScreen.ask("remote")
        }
    }
    Component {
        id: powerTile

        PowerTile { theme: host.theme }
    }
    Component {
        id: padTile

        ShortcutTile {
            theme: host.theme
            pad: Math.max(0, Number(host.kind.slice(9) || 1) - 1)
            onOpen: pluginScreen.ask("pad:" + pad)
        }
    }
    Component {
        id: batteryTile

        BatteryTile { theme: host.theme }
    }
    Component {
        id: actionsTile

        ActionsTile { theme: host.theme }
    }
    Component {
        id: gameTile

        GameTile { theme: host.theme }
    }
}
