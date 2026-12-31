import QtQuick

// A countdown, or a stopwatch when started from nothing. Flashes when time is up.
Rectangle {
    id: tile

    required property Theme theme
    readonly property real button: Math.min(72, height - 12, width * 0.18)

    radius: theme.corner * 0.75
    color: theme.card

    Rectangle {
        anchors.fill: parent
        radius: parent.radius
        color: tile.theme.accent
        visible: countdown.finished

        SequentialAnimation on opacity {
            running: countdown.finished
            loops: Animation.Infinite
            NumberAnimation { from: 0.15; to: 0.6; duration: 500 }
            NumberAnimation { from: 0.6; to: 0.15; duration: 500 }
        }
    }

    MouseArea {
        anchors.fill: parent
        enabled: countdown.finished
        onClicked: countdown.clear()
    }

    Column {
        anchors.verticalCenter: parent.verticalCenter
        x: Math.min(22, tile.width * 0.05)
        width: controls.x - x - 8

        Label {
            theme: tile.theme
            text: countdown.finished ? "TIME IS UP" : "TIMER"
            color: tile.theme.dim
            font.pixelSize: 20
            font.weight: Font.DemiBold
            font.letterSpacing: 2
        }

        Label {
            theme: tile.theme
            width: parent.width
            text: countdown.text
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 18
            font.pixelSize: Math.min(44, tile.height * 0.4)
        }
    }

    Row {
        id: controls

        anchors.right: parent.right
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter

        component Key: Btn {
            theme: tile.theme
            width: tile.button
            height: tile.button
            iconSize: 34
        }

        Key {
            label: "+5"
            color: "transparent"
            onTapped: countdown.add(5)
        }

        Key {
            icon: countdown.running ? "M7 5h4v14H7zM13 5h4v14h-4z" : "M8 5l12 7-12 7z"
            onTapped: countdown.toggle()
        }

        Key {
            visible: !countdown.idle
            icon: "M6 7.400L7.400 6 12 10.600 16.600 6 18 7.400 13.400 12 18 16.600 16.600 18 12 13.400 7.400 18 6 16.600 10.600 12z"
            onTapped: countdown.clear()
        }
    }
}
