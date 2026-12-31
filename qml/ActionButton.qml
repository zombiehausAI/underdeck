import QtQuick

// One action: an icon over a word, filled with the accent while it is switched on.
Rectangle {
    id: button

    required property Theme theme
    required property string icon
    required property string label
    property bool on: false
    readonly property color ink: on ? "#14130f" : theme.ink
    signal tapped()
    signal held()

    radius: theme.corner * 0.6
    color: on ? theme.accent : "transparent"
    scale: area.pressed ? 0.93 : 1

    Behavior on scale { NumberAnimation { duration: 80 } }

    Rectangle {
        anchors.fill: parent
        radius: parent.radius
        color: "white"
        opacity: area.pressed ? 0.18 : 0
    }

    Column {
        anchors.centerIn: parent
        width: parent.width
        spacing: 6

        Icon {
            anchors.horizontalCenter: parent.horizontalCenter
            path: button.icon
            color: button.ink
            size: 38
        }

        Text {
            width: parent.width
            text: button.label
            elide: Text.ElideRight
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 14
            horizontalAlignment: Text.AlignHCenter
            color: button.ink
            font.family: button.theme.font
            font.pixelSize: 20
        }
    }

    MouseArea {
        id: area

        anchors.fill: parent
        onClicked: button.tapped()
        onPressAndHold: button.held()
    }
}
