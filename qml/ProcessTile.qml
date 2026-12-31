import QtQuick

// The programs working the processor hardest.
Rectangle {
    id: tile

    required property Theme theme

    radius: theme.corner * 0.75
    color: theme.card
    clip: true
    Component.onCompleted: processes.watch(true)
    Component.onDestruction: processes.watch(false)

    Column {
        x: 20
        width: parent.width - 40
        anchors.verticalCenter: parent.verticalCenter

        Repeater {
            // As many as fit.
            model: processes.top.slice(0, Math.max(1, Math.floor((tile.height - 8) / 32)))

            Item {
                id: line

                required property var modelData

                width: parent.width
                height: 32

                Label {
                    theme: tile.theme
                    anchors.left: parent.left
                    anchors.right: figures.left
                    anchors.rightMargin: 12
                    anchors.verticalCenter: parent.verticalCenter
                    text: line.modelData.name
                    font.pixelSize: 22 * look.textScale
                }

                Label {
                    id: figures

                    theme: tile.theme
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    // Memory only where the tile is wide enough for both.
                    text: (tile.width > 380 ? (line.modelData.bytes / 1073741824).toFixed(1) + " GB   " : "")
                        + Math.round(line.modelData.cpu) + " %"
                    color: tile.theme.dim
                    font.pixelSize: 22 * look.textScale
                }
            }
        }
    }
}
