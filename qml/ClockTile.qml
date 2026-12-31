import QtQuick

// The time elsewhere; tap to choose the places.
Rectangle {
    id: tile

    required property Theme theme
    signal choose()

    function time(clock) {
        const minute = String(clock.minute).padStart(2, "0");
        return look.values["clock.12h"] ? (clock.hour % 12 || 12) + ":" + minute + (clock.hour < 12 ? " am" : " pm")
            : String(clock.hour).padStart(2, "0") + ":" + minute;
    }

    radius: theme.corner * 0.75
    color: theme.card
    clip: true

    Label {
        theme: tile.theme
        anchors.centerIn: parent
        visible: clocks.chosen.length === 0
        text: "Tap to add a place"
        color: tile.theme.dim
        font.pixelSize: 22 * look.textScale
    }

    Column {
        x: 20
        width: parent.width - 40
        anchors.verticalCenter: parent.verticalCenter

        Repeater {
            model: clocks.chosen.slice(0, Math.max(1, Math.floor((tile.height - 8) / 34)))

            Item {
                id: line

                required property var modelData

                width: parent.width
                height: 34

                Label {
                    theme: tile.theme
                    anchors.left: parent.left
                    anchors.right: there.left
                    anchors.rightMargin: 12
                    anchors.verticalCenter: parent.verticalCenter
                    text: line.modelData.city + (line.modelData.days > 0 ? " +1" : line.modelData.days < 0 ? " −1" : "")
                    color: tile.theme.dim
                    font.pixelSize: 21 * look.textScale
                }

                Label {
                    id: there

                    theme: tile.theme
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    text: tile.time(line.modelData)
                    font.pixelSize: 26 * look.textScale
                }
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        onClicked: tile.choose()
    }
}
