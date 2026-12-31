import QtQuick

// A touch target that answers the moment it is pressed. Shows an icon or a label.
Rectangle {
    id: button

    required property Theme theme
    property string icon: ""
    property string label: ""
    property color ink: theme.ink
    property real iconSize: 46
    property bool fixed: false // the way into settings never fades out
    readonly property real contentWidth: text.implicitWidth
    signal tapped()

    implicitWidth: label ? Math.max(120, text.implicitWidth + 60) : 104
    implicitHeight: label ? 72 : 104
    radius: height / 2
    color: label ? theme.chip : "transparent"
    opacity: (enabled ? 1 : 0.3) * (fixed ? 1 : theme.alpha("buttons"))
    scale: area.pressed ? 0.93 : 1

    Behavior on scale { NumberAnimation { duration: 80 } }

    Rectangle {
        anchors.fill: parent
        radius: parent.radius
        color: "white"
        opacity: area.pressed ? 0.18 : 0
    }

    Icon {
        anchors.centerIn: parent
        visible: button.icon !== ""
        path: button.icon
        color: button.ink
        size: button.iconSize
    }

    Text {
        id: text

        anchors.centerIn: parent
        width: Math.min(implicitWidth, parent.width - Math.min(40, parent.width * 0.2))
        text: button.label
        textFormat: Text.PlainText // names can come from other people
        elide: Text.ElideRight
        color: button.ink
        font.family: button.theme.font
        font.pixelSize: 26 * look.textScale
    }

    MouseArea {
        id: area

        anchors.fill: parent
        onClicked: button.tapped()
    }
}
