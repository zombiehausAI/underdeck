import QtQuick
import "icons.js" as Icons

// One of the user's buttons. Without an icon of its own it wears that of the program it opens.
Rectangle {
    id: key

    required property Theme theme
    required property var button
    readonly property var steps: button.steps ?? []
    readonly property var app: steps.length && steps[0].type === "app"
        ? apps.all.find(one => one.id === steps[0].value) ?? null : null
    readonly property color ink: button.colour ? theme.readableOn(color) : theme.ink
    readonly property bool side: width > height * 1.8
    readonly property real art: Math.max(20, Math.min(side ? height * 0.55 : height * 0.45, 64))
    signal tapped()
    signal held()

    radius: theme.corner * 0.6
    color: button.colour || theme.chip
    scale: area.pressed ? 0.93 : 1

    Behavior on scale { NumberAnimation { duration: 80 } }

    Rectangle {
        anchors.fill: parent
        radius: parent.radius
        color: "white"
        opacity: area.pressed ? 0.18 : 0
    }

    Grid {
        anchors.centerIn: parent
        columns: key.side ? 2 : 1
        spacing: key.side ? 12 : 4
        horizontalItemAlignment: Grid.AlignHCenter
        verticalItemAlignment: Grid.AlignVCenter

        Item {
            width: key.art
            height: key.art

            Icon {
                anchors.centerIn: parent
                visible: key.button.icon !== "" || !key.app
                path: Icons.paths[key.button.icon] ?? Icons.paths.bolt
                color: key.ink
                size: key.art
            }

            Image {
                anchors.fill: parent
                visible: key.button.icon === "" && key.app !== null
                source: visible ? "image://icon/" + key.app.icon : ""
                sourceSize: Qt.size(128, 128)
            }
        }

        Text {
            id: words

            readonly property real room: key.side ? key.width - key.art - 36 : key.width - 12

            // Measured apart, so that the width does not depend on itself.
            width: key.side ? Math.min(measure.advanceWidth + 2, room) : room
            visible: text !== "" && key.height > 56
            text: key.button.name || (key.app ? key.app.name : "")
            textFormat: Text.PlainText
            elide: Text.ElideRight
            horizontalAlignment: Text.AlignHCenter
            color: key.ink
            font.family: key.theme.font
            font.pixelSize: 20 * look.textScale

            TextMetrics {
                id: measure

                font: words.font
                text: words.text
            }
        }
    }

    MouseArea {
        id: area

        anchors.fill: parent
        onClicked: key.tapped()
        onPressAndHold: key.held()
    }
}
