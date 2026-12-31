import QtQuick

// One input: level meter, fader and mute. The fader follows the cube root of the volume, as
// the one in OBS does, so that the quiet end has room.
Rectangle {
    id: strip

    required property Theme theme
    required property string name
    readonly property var input: obsMixer.state[name] ?? ({})
    readonly property bool muted: input.muted === true
    readonly property real peak: obsMixer.levels[name] ?? -100
    property real held: -1 // where the finger is, while it is down
    readonly property real position: held >= 0 ? held : Math.cbrt(input.volume ?? 0)

    radius: 18
    color: "#1b1d26"

    Text {
        id: title

        x: 8
        y: 10
        width: parent.width - 16
        horizontalAlignment: Text.AlignHCenter
        text: strip.name
        textFormat: Text.PlainText
        elide: Text.ElideRight
        color: "#f4f4f6"
        font.family: strip.theme.font
        font.pixelSize: 22
    }

    Item {
        id: travel

        anchors.top: title.bottom
        anchors.bottom: mute.top
        anchors.margins: 16
        anchors.left: parent.left
        anchors.right: parent.right

        // Meter: -60 dB at the bottom, 0 at the top.
        Rectangle {
            x: 24
            width: 14
            height: parent.height
            radius: 7
            color: "#2a2d37"

            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: parent.height * Math.max(0, Math.min(1, (strip.peak + 60) / 60))
                radius: parent.radius
                color: strip.muted ? "#5a5d68" : strip.peak > -9 ? "#d9483f" : strip.peak > -20 ? "#d9a441" : "#3fae6a"
            }
        }

        Rectangle {
            x: 86
            width: 10
            height: parent.height
            radius: 5
            color: "#2a2d37"

            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: parent.height * strip.position
                radius: parent.radius
                color: strip.muted ? "#5a5d68" : "#4a6fd6"
            }
        }

        Rectangle {
            x: 91 - width / 2
            y: parent.height * (1 - strip.position) - height / 2
            width: 66
            height: 30
            radius: 10
            color: "#f4f4f6"
        }

        MouseArea {
            function move(at) {
                strip.held = Math.max(0, Math.min(1, 1 - at / height));
                obsMixer.setVolume(strip.name, strip.held * strip.held * strip.held);
            }

            anchors.fill: parent
            preventStealing: true
            onPressed: mouse => move(mouse.y)
            onPositionChanged: mouse => move(mouse.y)
            onReleased: strip.held = -1
            onCanceled: strip.held = -1
        }
    }

    Rectangle {
        id: mute

        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 8
        height: 70
        radius: 16
        color: strip.muted ? "#d9483f" : "#2a2d37"
        opacity: tap.pressed ? 0.7 : 1

        Text {
            anchors.centerIn: parent
            text: strip.muted ? "Muted" : strip.position > 0 ? (strip.input.db ?? 0).toFixed(0) + " dB" : "Off"
            color: "#f4f4f6"
            font.family: strip.theme.font
            font.pixelSize: 24
        }

        MouseArea {
            id: tap

            anchors.fill: parent
            onClicked: obsMixer.toggleMute(strip.name)
        }
    }
}
