import QtQuick
import "layouts.js" as Layouts

// Places every part for the style and orientation in use.
Item {
    id: dashboard

    readonly property bool wide: width >= height
    // "wide" is the Edge's strip, "deck" an ordinary landscape screen such as a Steam Deck's,
    // and "tall" the Edge stood upright. Other sizes scale from these three layouts.
    readonly property string shape: !wide ? "tall" : width / height < 2.4 ? "deck" : "wide"
    readonly property var canvas: ({ wide: [2560, 720], deck: [1600, 1000], tall: [720, 2560] })[shape]
    readonly property real zoom: Math.min(width / canvas[0], height / canvas[1])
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
    // The ambient style is only the clock and the music.
    readonly property bool quiet: skin.style === "ambient"
    readonly property var tiles: tileKey && !quiet ? tileKey.split(" ") : []
    readonly property var rects: Layouts.rects(skin.style, shape, stage.width,
        stage.height, tiles, pages.length > 1, music)
    // Off under Customise, Panels. The layout without it keeps its own moves and sizes.
    readonly property bool music: look.values["hide.media"] !== true
    readonly property string prefix: "place." + skin.style + "." + shape + "." + (music ? "" : "nomedia-")
    property bool arranging: false
    property string chosen: ""

    Theme { id: skin }

    // What a tile wants opened, from the dashboard or from a plugin's screen.
    Connections {
        target: pluginScreen

        function onAsked(what) {
            if (what.startsWith("settings:")) {
                pluginSettings.openFor(what.slice(9));
                return;
            }
            if (what.startsWith("connected:")) {
                connectedViews.open(what.slice(10));
                return;
            }
            if (what.startsWith("pad:")) {
                shortcutView.open(Number(what.slice(4)));
                return;
            }
            switch (what) {
            case "audio": audioView.visible = true; break;
            case "remote": remoteView.open(); break;
            case "twitch": twitchView.open(); break;
            case "watch": watchView.open(); break;
            case "downloads": rowsView.open(downloads, "Steam downloads", "Nothing is downloading"); break;
            case "drives": rowsView.open(drives, "Storage", "No drives"); break;
            case "scenes": scenes.visible = true; break;
            case "replays": replays.visible = true; break;
            case "mixer": appMixer.visible = true; break;
            case "obs": obsView.visible = true; break;
            case "notifications": notificationList.visible = true; break;
            case "calendar": calendarView.open(); break;
            case "places": places.visible = true; break;
            case "todo": todoList.visible = true; break;
            case "photos": photoView.open(); break;
            case "sounds": soundView.open(); break;
            case "visualiser": visualisers.visible = true; break;
            }
        }
    }

    Background {
        theme: skin
        anchors.fill: parent
    }

    Item {
        id: stage

        objectName: "sheets" // panels for typing lay themselves over this
        anchors.centerIn: parent
        width: dashboard.width / dashboard.zoom
        height: dashboard.height / dashboard.zoom
        scale: dashboard.zoom

        // Paper's dark column behind the clock.
        Rectangle {
            visible: skin.style === "paper" && dashboard.shape === "wide"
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
                big: dashboard.quiet
                ink: skin.style === "paper" && dashboard.shape === "wide" ? skin.background : skin.ink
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
                TileHost {
                    anchors.fill: parent
                    theme: skin
                    kind: modelData
                }
            }
        }

        Swiper {
            readonly property var rect: dashboard.rects.swipe ?? [0, 0, 0, 0]

            x: rect[0]
            y: rect[1]
            width: rect[2]
            height: rect[3]
            visible: dashboard.pages.length > 1 && !dashboard.arranging && !dashboard.quiet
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
            visible: dashboard.pages.length > 1 && !dashboard.quiet
            onPicked: index => dashboard.turn(index)
        }

        // The way into the settings cannot be moved, hidden or faded.
        Row {
            readonly property var rect: dashboard.rects.menu
            // With more buttons, the two that are always there become icons to make room.
            readonly property bool crowded: obs.connected || pluginScreen.offered.length > 0

            x: rect[0] + rect[2] - width
            y: rect[1]
            spacing: 12
            // Whatever is left over shrinks towards the right, away from the clock.
            scale: Math.min(1, rect[2] / Math.max(1, width))
            transformOrigin: Item.Right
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

            Repeater {
                model: pluginScreen.offered

                Btn {
                    required property var modelData

                    theme: skin
                    fixed: true
                    label: modelData.name
                    onTapped: pluginScreen.open(modelData.id)
                }
            }

            Btn {
                theme: skin
                fixed: true
                label: parent.crowded ? "" : "Customise"
                icon: parent.crowded ? "M4 6h9v2H4zM17 6h3v2h-3zM14 4h2v6h-2zM4 11h3v2H4zM11 11h9v2h-9zM8 9h2v6H8zM4 16h9v2H4zM17 16h3v2h-3zM14 14h2v6h-2z" : ""
                implicitWidth: parent.crowded ? 72 : Math.max(120, contentWidth + 60)
                implicitHeight: 72
                iconSize: 38
                onTapped: panel.visible = true
            }

            Btn {
                theme: skin
                fixed: true
                label: parent.crowded ? "" : "Hide"
                icon: parent.crowded ? "M5 17h14v3H5zM6.4 7L5 8.4l7 7 7-7L17.6 7 12 12.6z" : ""
                implicitWidth: parent.crowded ? 72 : Math.max(120, contentWidth + 60)
                implicitHeight: 72
                iconSize: 38
                onTapped: app.hide()
            }
        }

        ArrangeBar {
            theme: skin
            board: dashboard
            visible: dashboard.arranging
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 20
        }

        Panel {
            id: panel

            theme: skin
            prefix: dashboard.prefix
            width: dashboard.wide ? Math.min(1720, parent.width) : parent.width
            height: dashboard.wide ? parent.height : 1500
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            onArrange: {
                visible = false;
                dashboard.arranging = true;
            }
        }

        // Not over the settings: turning a plugin on should not snatch the screen away.
        Loader {
            id: pluginView

            anchors.fill: parent
            active: pluginScreen.plugin !== null && !panel.visible

            sourceComponent: StageView { theme: skin }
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

        AudioView {
            id: audioView

            theme: skin
            anchors.fill: parent
        }

        RowsView {
            id: rowsView

            theme: skin
            anchors.fill: parent
        }

        ShortcutView {
            id: shortcutView

            theme: skin
            anchors.fill: parent
        }

        RemoteView {
            id: remoteView

            theme: skin
            anchors.fill: parent
        }

        WatchView {
            id: watchView

            theme: skin
            anchors.fill: parent
        }

        TwitchView {
            id: twitchView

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

        VisView {
            id: visualiserView

            theme: skin
            anchors.fill: parent
        }

        PickList {
            id: visualisers

            theme: skin
            anchors.fill: parent
            model: [{ name: "full", label: "Fill the screen", current: false }].concat(
                visualiserView.styles.map(style => ({ name: style[0], label: style[1],
                    current: (look.values.visualiser ?? "bars") === style[0] })))
            onPicked: name => name === "full" ? visualiserView.open() : look.set("visualiser", name)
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

        PluginSettings {
            id: pluginSettings

            theme: skin
            // Back to the dashboard, so the game can take the screen when it starts.
            onFinished: {
                panel.visible = false;
                if (pluginScreen.plugin && !pluginScreen.plugin.game)
                    pluginScreen.close();
            }
        }

        AlertStack {
            visible: !(pluginView.item && pluginView.item.ownAlerts)
            theme: skin
            width: Math.min(900, parent.width - 48)
            anchors.horizontalCenter: parent.horizontalCenter
            y: dashboard.wide ? 8 : 104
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
