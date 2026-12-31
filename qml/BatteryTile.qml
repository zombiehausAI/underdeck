import QtQuick

// Charge left in controllers, mice, keyboards and headsets, one to a row. Red when low.
Rectangle {
    id: tile

    required property Theme theme

    radius: theme.corner * 0.75
    color: theme.card
    clip: true

    Column {
        x: 20
        width: parent.width - 40
        anchors.verticalCenter: parent.verticalCenter

        Repeater {
            // As many as fit.
            model: batteries.devices.slice(0, Math.max(1, Math.floor((tile.height - 8) / 34)))

            Item {
                id: line

                required property var modelData
                readonly property color ink: modelData.low ? "#ff5a4f" : tile.theme.ink

                width: parent.width
                height: 34

                Label {
                    theme: tile.theme
                    anchors.left: parent.left
                    anchors.right: charge.left
                    anchors.rightMargin: 12
                    anchors.verticalCenter: parent.verticalCenter
                    text: line.modelData.name
                    color: line.modelData.low ? line.ink : tile.theme.dim
                    font.pixelSize: 21 * look.textScale
                }

                Label {
                    id: charge

                    theme: tile.theme
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    text: (line.modelData.charging ? "⚡ " : "") + (line.modelData.rough || line.modelData.level + " %")
                    color: line.ink
                    font.pixelSize: 26 * look.textScale
                }
            }
        }
    }
}
