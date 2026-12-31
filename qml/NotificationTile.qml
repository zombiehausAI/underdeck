import QtQuick

// The latest notifications; tap for all of them.
Rectangle {
    id: tile

    required property Theme theme
    signal open()

    radius: theme.corner * 0.75
    color: theme.card
    clip: true

    Label {
        theme: tile.theme
        anchors.centerIn: parent
        visible: notifications.items.length === 0
        text: "No notifications"
        color: tile.theme.dim
        font.pixelSize: 24 * look.textScale
    }

    Column {
        x: 20
        width: parent.width - 40
        anchors.verticalCenter: parent.verticalCenter
        spacing: 8

        Repeater {
            // As many as fit.
            model: notifications.items.slice(0, Math.max(1, Math.floor((tile.height - 8) / 62)))

            NotificationRow {
                required property var modelData

                theme: tile.theme
                item: modelData
                width: parent.width
                size: 21
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        onClicked: tile.open()
    }
}
