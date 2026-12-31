import QtQuick
import "layouts.js" as Layouts

// Places every part for the style and orientation in use.
Item {
    id: dashboard

    readonly property bool wide: width >= height
    // Designed for the Edge; other sizes scale from these two layouts.
    readonly property real zoom: wide ? Math.min(width / 2560, height / 720) : Math.min(width / 720, height / 2560)
    // Through a string, so that the tiles are rebuilt only when the list really changes.
    readonly property string shownKey: (games.running.name ? ["game"] : [])
        .concat(monitor.ids, plugins.active.map(id => "plugin-" + id),
                notifications.enabled ? "notifications" : [],
                batteries.devices.length ? "batteries" : [], obs.connected ? "obs" : [], Layouts.optional, "actions")
        .filter(id => Layouts.optional.indexOf(id) >= 0 ? look.values["hide." + id] === false
                : look.values["hide." + id] !== true).join(" ")
    readonly property var shown: shownKey ? shownKey.split(" ") : []
    // Only pages with something on them exist.
    readonly property var pages: [1, 2, 3].filter(n => shown.some(id => pageOf(id) === n))
    property int turned: 0
    readonly property int page: Math.max(0, Math.min(turned, pages.length - 1))
    readonly property string tileKey: shown.filter(id => pageOf(id) === pages[page]).join(" ")

    function pageOf(id) {
        return look.values["page." + id] ?? 1;
    }

    function turn(to) {
        turned = Math.max(0, Math.min(to, pages.length - 1));
    }
    readonly property var tiles: tileKey ? tileKey.split(" ") : []
    readonly property var rects: Layouts.rects(skin.style, wide, stage.width,
        stage.height, tiles, pages.length > 1)
    readonly property string prefix: "place." + skin.style + "." + (wide ? "wide" : "tall") + "."
    property bool arranging: false
    property string chosen: ""

    Theme { id: skin }

    Background {
        theme: skin
        anchors.fill: parent
    }

    Item {
        id: stage

        anchors.centerIn: parent
        width: dashboard.width / dashboard.zoom
        height: dashboard.height / dashboard.zoom
        scale: dashboard.zoom

        // Paper's dark column behind the clock.
        Rectangle {
            visible: skin.style === "paper" && dashboard.wide
            width: 500
            height: parent.height
            color: skin.ink
            opacity: skin.alpha("cards") * skin.alpha("background")
        }

        component Piece: Part {
            rect: dashboard.rects[name]
            prefix: dashboard.prefix
            arranging: dashboard.arranging
            chosen: dashboard.chosen
            onPicked: name => dashboard.chosen = name
        }

        Piece {
            name: "clock"
            Clock {
                anchors.fill: parent
                theme: skin
                ink: skin.style === "paper" && dashboard.wide ? skin.background : skin.ink
            }
        }
        Piece {
            name: "art"
            CoverArt { anchors.fill: parent; theme: skin }
        }
        Piece {
            name: "players"
            PlayerList { anchors.fill: parent; theme: skin }
        }
        Piece {
            name: "title"
            TitleBlock { anchors.fill: parent; theme: skin }
        }
        Piece {
            name: "seek"
            SeekBar { anchors.fill: parent; theme: skin }
        }
        Piece {
            name: "transport"
            Transport { anchors.fill: parent; theme: skin }
        }
        Piece {
            name: "sound"
            SoundBar { anchors.fill: parent; theme: skin; onPickOutput: outputs.visible = true; onOpenMixer: appMixer.visible = true }
        }

        Repeater {
            model: dashboard.tiles

            Piece {
                required property string modelData

                name: modelData
                Loader {
                    anchors.fill: parent
                    sourceComponent: Layouts.connected.indexOf(modelData) >= 0 ? connectedTile
                        : modelData.startsWith("plugin-") ? pluginTile
                        : ({ game: gameTile, actions: actionsTile, obs: obsTile, batteries: batteryTile,
                            notifications: notificationTile,
                            processes: processTile, calendar: calendarTile, spectrum: spectrumTile,
                            clocks: clockTile, todo: todoTile, photos: photoTile,
                            updates: updatesTile, sounds: soundTile })[modelData]
                        ?? statTile
                }

                Component {
                    id: connectedTile

                    ConnectedTile {
                        theme: skin
                        kind: modelData
                        onOpen: kind => connectedViews.open(kind)
                    }
                }
                Component {
                    id: statTile

                    Tile {
                        theme: skin
                        reading: monitor.readings[modelData]
                        tone: skin.tone(modelData)
                    }
                }
                Component {
                    id: pluginTile

                    PluginTile {
                        theme: skin
                        plugin: plugins.find(modelData.slice(7))
                    }
                }
                Component {
                    id: obsTile

                    ObsTile {
                        theme: skin
                        onPickScene: scenes.visible = true
                        onPickReplay: replays.visible = true
                    }
                }
                Component {
                    id: notificationTile

                    NotificationTile {
                        theme: skin
                        onOpen: notificationList.visible = true
                    }
                }
                Component {
                    id: processTile

                    ProcessTile { theme: skin }
                }
                Component {
                    id: spectrumTile

                    SpectrumTile { theme: skin }
                }
                Component {
                    id: calendarTile

                    CalendarTile {
                        theme: skin
                        onOpen: calendarView.open()
                    }
                }
                Component {
                    id: clockTile

                    ClockTile {
                        theme: skin
                        onChoose: places.visible = true
                    }
                }
                Component {
                    id: todoTile

                    TodoTile {
                        theme: skin
                        onOpen: todoList.visible = true
                    }
                }
                Component {
                    id: photoTile

                    PhotoTile {
                        theme: skin
                        onOpen: photoView.open()
                    }
                }
                Component {
                    id: updatesTile

                    UpdatesTile { theme: skin }
                }
                Component {
                    id: soundTile

                    SoundTile {
                        theme: skin
                        onOpen: soundView.open()
                    }
                }
                Component {
                    id: batteryTile

                    BatteryTile { theme: skin }
                }
                Component {
                    id: actionsTile

                    ActionsTile { theme: skin }
                }
                Component {
                    id: gameTile

                    GameTile { theme: skin }
                }
            }
        }

        Swiper {
            readonly property var rect: dashboard.rects.swipe ?? [0, 0, 0, 0]

            x: rect[0]
            y: rect[1]
            width: rect[2]
            height: rect[3]
            visible: dashboard.pages.length > 1 && !dashboard.arranging
            onSwiped: direction => dashboard.turn(dashboard.page + direction)
        }

        Pager {
            readonly property var rect: dashboard.rects.pager ?? [0, 0, 0, 0]

            theme: skin
            count: dashboard.pages.length
            current: dashboard.page
            x: rect[0] + (rect[2] - width) / 2
            y: rect[1]
            height: rect[3]
            visible: dashboard.pages.length > 1
            onPicked: index => dashboard.turn(index)
        }

        // The way into the settings cannot be moved, hidden or faded.
        Row {
            readonly property var rect: dashboard.rects.menu

            x: rect[0] + rect[2] - width
            y: rect[1]
            spacing: 12
            visible: !dashboard.arranging

            Btn {
                theme: skin
                fixed: true
                label: "Launch"
                onTapped: {
                    launcher.open();
                }
            }

            Btn {
                theme: skin
                fixed: true
                label: "OBS"
                visible: obs.connected
                onTapped: obsView.visible = true
            }

            Btn {
                theme: skin
                fixed: true
                label: "Customise"
                onTapped: panel.visible = true
            }

            Btn {
                theme: skin
                fixed: true
                label: "Hide"
                onTapped: app.hide()
            }
        }

        Rectangle {
            visible: dashboard.arranging
            anchors.centerIn: arrangeBar
            width: arrangeBar.width + 24
            height: arrangeBar.height + 16
            radius: height / 2
            color: "#181a20"
        }

        Row {
            id: arrangeBar

            visible: dashboard.arranging
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 12
            spacing: 12

            Choice {
                theme: skin
                label: "Hide or show"
                // The clock may move but not vanish; the other parts may do both.
                enabled: dashboard.chosen !== "" && dashboard.chosen !== "clock"
                onTapped: {
                    const key = dashboard.prefix + dashboard.chosen, place = look.values[key] ?? {};
                    look.set(key, Object.assign({}, place, { gone: !place.gone }));
                }
            }

            Choice {
                theme: skin
                label: "Reset layout"
                onTapped: look.removePrefix(dashboard.prefix)
            }

            Choice {
                theme: skin
                label: "Done"
                color: "#4a6fd6"
                onTapped: {
                    dashboard.arranging = false;
                    dashboard.chosen = "";
                }
            }
        }

        Panel {
            id: panel

            theme: skin
            prefix: dashboard.prefix
            width: dashboard.wide ? 1720 : parent.width
            height: dashboard.wide ? parent.height : 1500
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            onArrange: {
                visible = false;
                dashboard.arranging = true;
            }
        }

        NightShade { anchors.fill: parent }

        UpdateBanner {
            theme: skin
            // Over the cover art, clear of every control.
            anchors.left: parent.left
            anchors.bottom: parent.bottom
            anchors.margins: 16
        }

        LaunchList {
            id: launcher

            theme: skin
            anchors.fill: parent
        }

        ObsView {
            id: obsView

            theme: skin
            anchors.fill: parent
            wide: dashboard.wide
            onPickReplay: replays.visible = true
        }

        TodoList {
            id: todoList

            theme: skin
            anchors.fill: parent
        }

        SoundView {
            id: soundView

            theme: skin
            anchors.fill: parent
        }

        PhotoView {
            id: photoView

            theme: skin
            anchors.fill: parent
        }

        PickList {
            id: places

            theme: skin
            anchors.fill: parent
            model: clocks.choices
            onPicked: name => clocks.toggle(name)
        }

        CalendarView {
            id: calendarView

            theme: skin
            wide: dashboard.wide
            anchors.fill: parent
        }

        ConnectedViews {
            id: connectedViews

            theme: skin
            anchors.fill: parent
        }

        NotificationList {
            id: notificationList

            theme: skin
            anchors.fill: parent
        }

        AppMixer {
            id: appMixer

            theme: skin
            anchors.fill: parent
        }

        PickList {
            id: outputs

            theme: skin
            anchors.fill: parent
            model: volume.outputs
            onPicked: name => volume.setOutput(name)
        }

        PickList {
            id: replays

            theme: skin
            anchors.fill: parent
            model: [30, 60, 300, 600].map(seconds => ({ name: String(seconds), current: obs.replaying
                    && obs.replaySeconds === seconds, label: "Keep the last "
                    + (seconds < 60 ? seconds + " seconds" : seconds === 60 ? "minute" : seconds / 60 + " minutes") }))
                .concat(obs.replaying ? [{ name: "0", current: false, label: "Turn replay off" }] : [])
            onPicked: name => obs.keepReplay(Number(name))
        }

        PickList {
            id: scenes

            theme: skin
            anchors.fill: parent
            model: obs.scenes
            onPicked: name => obs.setScene(name)
        }
    }
}
