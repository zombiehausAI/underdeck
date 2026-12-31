import QtQuick

// The music as bars.
Rectangle {
    id: tile

    required property Theme theme

    radius: theme.corner * 0.75
    color: theme.card
    Component.onCompleted: spectrum.watch(true)
    Component.onDestruction: spectrum.watch(false)

    Row {
        id: row

        anchors.fill: parent
        anchors.margins: 14
        spacing: 4

        Repeater {
            model: 24

            Item {
                required property int index

                width: (row.width - 23 * row.spacing) / 24
                height: row.height

                Rectangle {
                    anchors.bottom: parent.bottom
                    width: parent.width
                    height: Math.max(4, parent.height * (spectrum.levels[index] ?? 0))
                    radius: Math.min(4, width / 2)
                    color: tile.theme.accent
                }
            }
        }
    }
}
