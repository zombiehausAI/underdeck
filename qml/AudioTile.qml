import QtQuick

// What is playing to where, and which microphone. Tap a name to change it.
Rectangle {
    id: tile

    required property Theme theme
    signal open()

    radius: theme.corner * 0.75
    color: theme.card
    clip: true

    component Line: Item {
        id: line

        property string icon
        property string text
        property bool off: false
        signal toggle()

        width: parent.width
        height: (tile.height - 16) / 2

        ActionButton {
            id: mute

            theme: tile.theme
            width: 56
            height: parent.height
            on: line.off
            icon: line.icon
            label: ""
            onTapped: line.toggle()
        }

        Label {
            theme: tile.theme
            anchors.left: mute.right
            anchors.leftMargin: 8
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            text: line.text
            font.pixelSize: Math.min(19 * look.textScale, line.height * 0.55)
            wrapMode: Text.Wrap
            maximumLineCount: line.height >= font.pixelSize * 2.8 ? 2 : 1

            MouseArea {
                anchors.fill: parent
                anchors.margins: -12
                onClicked: tile.open()
            }
        }
    }

    Column {
        x: 8
        y: 8
        width: parent.width - 16

        Line {
            icon: "M3 9v6h4l5 5V4L7 9zM16 8a5 5 0 0 1 0 8z"
            text: volume.ready ? volume.output : "No speakers"
            off: volume.muted
            onToggle: volume.toggleMute()
        }

        Line {
            icon: "M12 14a3 3 0 0 0 3-3V5a3 3 0 0 0-6 0v6a3 3 0 0 0 3 3zM17 11a5 5 0 0 1-10 0H5a7 7 0 0 0 6 6.900V21h2v-3.100A7 7 0 0 0 19 11z"
            text: volume.micReady ? volume.input : "No microphone"
            off: volume.micMuted
            onToggle: volume.toggleMic()
        }
    }
}
