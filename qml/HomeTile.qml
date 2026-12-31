import QtQuick

// The chosen lights and switches as buttons, lit when on.
Rectangle {
    id: tile

    required property Theme theme
    signal open()
    readonly property int columns: Math.max(1, Math.floor((width - 16) / 200))
    readonly property int rows: Math.max(1, Math.floor((height - 16) / 64))
    readonly property var shown: homeAssistant.chosen.slice(0, columns * rows - 1)
    readonly property int used: shown.length ? Math.ceil((shown.length + 1) / columns) : 1
    readonly property string prompt: !homeAssistant.connected ? "Tap to connect Home Assistant"
        : homeAssistant.status || "Tap to choose devices"

    radius: theme.corner * 0.75
    color: theme.card
    clip: true
    Component.onCompleted: homeAssistant.watch(true)
    Component.onDestruction: homeAssistant.watch(false)

    // With nothing to press yet, say why; a tap anywhere helps.
    Label {
        theme: tile.theme
        anchors.centerIn: parent
        width: Math.min(implicitWidth, parent.width - 32)
        visible: tile.shown.length === 0
        text: tile.prompt
        color: tile.theme.dim
        font.pixelSize: 22 * look.textScale
    }

    MouseArea {
        anchors.fill: parent
        onClicked: tile.open()
    }

    Grid {
        id: grid

        anchors.fill: parent
        anchors.margins: 8
        columns: tile.columns
        spacing: 6
        visible: tile.shown.length > 0

        Repeater {
            model: tile.shown.concat([{ id: "", name: "More…", on: false }])

            Btn {
                required property var modelData

                theme: tile.theme
                width: (grid.width - (tile.columns - 1) * grid.spacing) / tile.columns
                height: Math.min(130, (grid.height - (tile.used - 1) * grid.spacing) / tile.used)
                label: modelData.name
                color: modelData.on ? tile.theme.accent : tile.theme.chip
                ink: modelData.on ? "#14130f" : tile.theme.ink
                onTapped: modelData.id ? homeAssistant.press(modelData.id) : tile.open()
            }
        }
    }
}
