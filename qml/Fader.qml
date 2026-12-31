import QtQuick

// A tall strip with a name, a fader and a mute button, and a level meter where there is one.
Rectangle {
    id: strip

    required property Theme theme
    required property string name
    property bool muted: false
    property real value: 0        // where the handle belongs, 0 to 1
    property real peak: NaN       // in dB; no meter without it
    property string reading: ""   // shown on the mute button while not muted
    property real held: -1        // where the finger is, while it is down
    readonly property real position: held >= 0 ? held : value
    signal moved(real to)
    signal muteTapped()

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
        font.pixelSize: 22 * look.textScale
    }

    Item {
        id: travel

        anchors.top: title.bottom
        anchors.bottom: mute.top
        anchors.margins: 16
        anchors.left: parent.left
        anchors.right: parent.right

        // Meter: -60 dB at the bottom, 0 at the top. The colours stay where they are and the
        // level uncovers them, as in OBS.
        Rectangle {
            id: meter

            visible: !isNaN(strip.peak)
            x: 24
            width: 14
            height: parent.height
            radius: 7
            color: "#2a2d37"

            Item {
                anchors.bottom: parent.bottom
                width: parent.width
                height: parent.height * Math.max(0, Math.min(1, (strip.peak + 60) / 60))
                clip: true

                Repeater {
                    model: [{ from: -60, to: -20, colour: "#3fae6a" }, { from: -20, to: -9, colour: "#d9a441" },
                            { from: -9, to: 0, colour: "#d9483f" }]

                    Rectangle {
                        required property var modelData

                        width: meter.width
                        // Measured from the foot, which the uncovering part shares with the meter.
                        y: parent.height - meter.height * (modelData.to + 60) / 60
                        height: meter.height * (modelData.to - modelData.from) / 60
                        color: strip.muted ? "#5a5d68" : modelData.colour
                    }
                }
            }
        }

        Rectangle {
            x: isNaN(strip.peak) ? (parent.width - width) / 2 : 86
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
            x: (isNaN(strip.peak) ? parent.width / 2 : 91) - width / 2
            y: parent.height * (1 - strip.position) - height / 2
            width: 66
            height: 30
            radius: 10
            color: "#f4f4f6"
        }

        MouseArea {
            function move(at) {
                strip.held = Math.max(0, Math.min(1, 1 - at / height));
                strip.moved(strip.held);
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
            text: strip.muted ? "Muted" : strip.reading
            color: "#f4f4f6"
            font.family: strip.theme.font
            font.pixelSize: 24 * look.textScale
        }

        MouseArea {
            id: tap

            anchors.fill: parent
            onClicked: strip.muteTapped()
        }
    }
}
