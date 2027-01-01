import QtQuick

// An extra screen while a game is on: a plugin's page and its warnings, nothing else.
Item {
    id: side

    // The same three canvases as the dashboard, so a page is laid out alike on both.
    readonly property bool wide: width >= height
    readonly property string shape: !wide ? "tall" : width / height < 2.4 ? "deck" : "wide"
    readonly property var canvas: ({ wide: [2560, 720], deck: [1600, 1000], tall: [720, 2560] })[shape]
    readonly property real zoom: Math.min(width / canvas[0], height / canvas[1])

    Theme { id: skin }

    Background {
        theme: skin
        anchors.fill: parent
    }

    Item {
        anchors.centerIn: parent
        width: side.width / side.zoom
        height: side.height / side.zoom
        scale: side.zoom

        Loader {
            id: view

            anchors.fill: parent
            active: pluginScreen.plugin !== null
            sourceComponent: StageView { theme: skin }
        }

        NightShade { anchors.fill: parent }

        AlertStack {
            visible: !(view.item && view.item.ownAlerts)
            theme: skin
            width: Math.min(900, parent.width - 48)
            anchors.horizontalCenter: parent.horizontalCenter
            y: side.wide ? 8 : 104
        }
    }
}
