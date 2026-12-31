import QtQuick

// The way to the keyboard and touchpad.
Rectangle {
    id: tile

    required property Theme theme
    signal open()

    radius: theme.corner * 0.75
    color: theme.card
    clip: true
    scale: area.pressed ? 0.97 : 1

    Behavior on scale { NumberAnimation { duration: 80 } }

    Row {
        anchors.centerIn: parent
        spacing: 18

        Icon {
            anchors.verticalCenter: parent.verticalCenter
            path: "M3 5h18a2 2 0 0 1 2 2v10a2 2 0 0 1-2 2H3a2 2 0 0 1-2-2V7a2 2 0 0 1 2-2zM4 8v2h2V8zM8 8v2h2V8zM12 8v2h2V8zM16 8v2h4V8zM4 12v2h4v-2zM10 12v2h2v-2zM14 12v2h2v-2zM18 12v2h2v-2zM7 15v2h10v-2z"
            color: tile.theme.ink
            size: 40
        }

        Label {
            theme: tile.theme
            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(implicitWidth, tile.width - 82)
            text: "Keyboard"
            font.pixelSize: 24 * look.textScale
        }
    }

    MouseArea {
        id: area

        anchors.fill: parent
        onClicked: tile.open()
    }
}
