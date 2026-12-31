import QtQuick

// Who is online on Steam, players first; tap for everyone.
Rectangle {
    id: tile

    required property Theme theme
    signal open()

    radius: theme.corner * 0.75
    color: theme.card
    clip: true
    Component.onCompleted: friends.watch(true)
    Component.onDestruction: friends.watch(false)

    Label {
        theme: tile.theme
        anchors.centerIn: parent
        width: Math.min(implicitWidth, parent.width - 32)
        visible: !friends.connected || friends.online.length === 0
        text: !friends.connected ? "Tap to add your Steam key" : friends.status
        color: tile.theme.dim
        font.pixelSize: 22 * look.textScale
    }

    Column {
        x: 20
        width: parent.width - 40
        anchors.verticalCenter: parent.verticalCenter

        Repeater {
            model: friends.online.slice(0, Math.max(1, Math.floor((tile.height - 8) / 32)))

            Item {
                id: line

                required property var modelData

                width: parent.width
                height: 32

                Label {
                    theme: tile.theme
                    width: parent.width * 0.45
                    anchors.verticalCenter: parent.verticalCenter
                    text: line.modelData.name
                    font.pixelSize: 22 * look.textScale
                }

                Label {
                    theme: tile.theme
                    x: parent.width * 0.48
                    width: parent.width * 0.52
                    anchors.verticalCenter: parent.verticalCenter
                    horizontalAlignment: Text.AlignRight
                    text: line.modelData.game || "Online"
                    color: line.modelData.game ? tile.theme.accent : tile.theme.dim
                    font.pixelSize: 20 * look.textScale
                }
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        onClicked: tile.open()
    }
}
