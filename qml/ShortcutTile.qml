import QtQuick

// As many of a pad's buttons as fit, and a way to all of them.
Rectangle {
    id: tile

    required property Theme theme
    required property int pad
    signal open()

    readonly property var buttons: pads.all[pad]
    readonly property int columns: Math.max(1, Math.floor((width - 8) / 100))
    readonly property int rows: Math.max(1, Math.floor((height - 8) / 72))
    // The last place is the way to the rest and to editing.
    readonly property int shown: Math.min(buttons.length, columns * rows - 1)
    readonly property int across: Math.min(columns, shown + 1)
    readonly property int down: Math.ceil((shown + 1) / across)

    radius: theme.corner * 0.75
    color: theme.card
    clip: true

    Label {
        theme: tile.theme
        anchors.centerIn: parent
        visible: tile.buttons.length === 0
        text: "Tap to add shortcuts"
        color: tile.theme.dim
        font.pixelSize: 22 * look.textScale
    }

    MouseArea {
        anchors.fill: parent
        enabled: tile.buttons.length === 0
        onClicked: tile.open()
    }

    Grid {
        x: 8
        y: 8
        visible: tile.buttons.length > 0
        columns: tile.across
        spacing: 8

        Repeater {
            model: tile.shown

            ShortcutKey {
                required property int index

                theme: tile.theme
                button: tile.buttons[index] ?? ({})
                width: (tile.width - 8 - 8 * tile.across) / tile.across
                height: (tile.height - 8 - 8 * tile.down) / tile.down
                onTapped: pads.press(tile.pad, index)
                onHeld: tile.open()
            }
        }

        Btn {
            theme: tile.theme
            width: (tile.width - 8 - 8 * tile.across) / tile.across
            height: (tile.height - 8 - 8 * tile.down) / tile.down
            radius: tile.theme.corner * 0.6
            label: tile.shown < tile.buttons.length ? "+" + (tile.buttons.length - tile.shown) : "Edit"
            onTapped: tile.open()
        }
    }
}
