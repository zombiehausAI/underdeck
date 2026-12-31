import QtQuick

// A row of lit blocks for a level from 0 to 1.
Item {
    id: bar

    required property var theme
    property real value: 0
    property string label: ""
    property color tone: theme.accent
    property int segments: 24
    property real warnBelow: -1
    property real warnAbove: 2
    readonly property color shade: value <= warnBelow || value >= warnAbove ? bar.theme.danger : tone

    implicitHeight: 72

    Text {
        text: bar.label.toUpperCase()
        textFormat: Text.PlainText
        color: bar.theme.dim
        font.family: bar.theme.font
        font.pixelSize: 20 * look.textScale
        font.letterSpacing: 2
    }

    Text {
        anchors.right: parent.right
        text: Math.round(bar.value * 100) + "%"
        color: bar.shade
        font.family: bar.theme.font
        font.pixelSize: 22 * look.textScale
        font.weight: Font.Bold
    }

    Row {
        anchors.bottom: parent.bottom
        width: parent.width
        height: parent.height - 34
        spacing: 4

        Repeater {
            model: bar.segments

            Rectangle {
                required property int index
                readonly property bool lit: index < Math.round(bar.value * bar.segments)

                width: (bar.width - 4 * (bar.segments - 1)) / bar.segments
                height: parent.height
                radius: 3
                color: lit ? bar.shade : bar.theme.rail

                Behavior on color { ColorAnimation { duration: 160 } }
            }
        }
    }
}
