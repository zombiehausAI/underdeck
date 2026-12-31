import QtQuick

// The first few sounds as buttons; the last opens them all.
Rectangle {
    id: tile

    required property Theme theme
    signal open()
    readonly property int columns: Math.max(1, Math.floor((width - 16) / 200))
    readonly property int rows: Math.max(1, Math.floor((height - 16) / 64))
    readonly property var shown: sounds.all.slice(0, columns * rows - 1)

    // Only as many rows as are needed, so the buttons are as big as the tile allows.
    readonly property int used: sounds.all.length ? Math.ceil((shown.length + 1) / columns) : 1

    radius: theme.corner * 0.75
    color: theme.card
    clip: true

    Grid {
        id: grid

        anchors.fill: parent
        anchors.margins: 8
        columns: tile.columns
        spacing: 6

        Repeater {
            model: tile.shown.concat([sounds.all.length ? "All…" : "Tap to choose sounds"])

            Btn {
                required property string modelData
                required property int index

                theme: tile.theme
                width: sounds.all.length ? (grid.width - (tile.columns - 1) * grid.spacing) / tile.columns : grid.width
                height: Math.min(130, (grid.height - (tile.used - 1) * grid.spacing) / tile.used)
                label: modelData
                onTapped: index < tile.shown.length ? sounds.play(index) : tile.open()
            }
        }
    }
}
