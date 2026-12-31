import QtQuick

// What is left to do; tap for the list.
Rectangle {
    id: tile

    required property Theme theme
    signal open()
    readonly property var pending: todos.items.filter(item => !item.done)

    radius: theme.corner * 0.75
    color: theme.card
    clip: true

    Label {
        theme: tile.theme
        anchors.centerIn: parent
        visible: tile.pending.length === 0
        text: todos.items.length ? "All done" : "Tap to start a list"
        color: tile.theme.dim
        font.pixelSize: 22 * look.textScale
    }

    Column {
        x: 20
        width: parent.width - 40
        anchors.verticalCenter: parent.verticalCenter

        Repeater {
            model: tile.pending.slice(0, Math.max(1, Math.floor((tile.height - 8) / 32)))

            Item {
                id: line

                required property var modelData

                width: parent.width
                height: 32

                Label {
                    theme: tile.theme
                    width: parent.width
                    anchors.verticalCenter: parent.verticalCenter
                    text: "•  " + line.modelData.text
                    font.pixelSize: 22 * look.textScale
                }
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        onClicked: tile.open()
    }
}
