import QtQuick

// One action: an icon over a word, filled with the accent while it is switched on.
Rectangle {
    id: button

    required property Theme theme
    required property string icon
    required property string label
    property bool on: false
    property bool beside: false // the word beside the icon, where there is no height for both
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

    Grid {
        anchors.centerIn: parent
        columns: button.beside ? 2 : 1
        spacing: 6
        horizontalItemAlignment: Grid.AlignHCenter
        verticalItemAlignment: Grid.AlignVCenter

        Item {
            width: button.beside ? 24 : 38
            height: width

            Icon {
                anchors.centerIn: parent
                path: button.icon
                color: button.ink
                size: parent.width
            }
        }

        Text {
            width: button.beside ? button.width - 30 : button.width
            visible: button.label !== ""
            text: button.label
            elide: Text.ElideRight
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 11
            horizontalAlignment: button.beside ? Text.AlignLeft : Text.AlignHCenter
            color: button.ink
            font.family: button.theme.font
            font.pixelSize: (button.beside ? 18 : 20) * look.textScale
        }
    }

    MouseArea {
        id: area

        anchors.fill: parent
        onClicked: button.tapped()
        onPressAndHold: button.held()
    }
}
