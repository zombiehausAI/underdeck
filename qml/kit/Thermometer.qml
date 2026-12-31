import QtQuick

// A temperature as a column of liquid between from and to, cold blue to hot red.
Item {
    id: meter

    required property var theme
    property real value: 0
    property bool known: true
    property real from: -40
    property real to: 60
    property real coldBelow: 0
    property real hotAbove: 40
    property string label: ""
    property string unit: "°C"
    property int decimals: 0
    readonly property color shade: value >= hotAbove ? theme.danger : value <= coldBelow ? "#5cb8ff" : theme.accent
    property real shown: known ? Math.max(0, Math.min(1, (value - from) / (to - from || 1))) : 0

    Behavior on shown { NumberAnimation { duration: 600; easing.type: Easing.OutCubic } }

    Item {
        id: glass

        x: parent.width / 2 - 24
        width: 48
        height: parent.height - 66

        Rectangle {
            x: 12
            width: 24
            height: parent.height - 24
            radius: 12
            color: meter.theme.chip
            border.width: 2
            border.color: Qt.alpha(meter.shade, 0.6)
        }

        Rectangle {
            x: 18
            width: 12
            height: (glass.height - 56) * meter.shown + 12
            y: glass.height - 40 - height
            radius: 6
            color: meter.shade
        }

        Rectangle {
            y: parent.height - 48
            width: 48
            height: 48
            radius: 24
            color: meter.known ? meter.shade : meter.theme.chip
        }

        Repeater {
            model: 6

            Rectangle {
                required property int index

                x: 40
                y: 12 + index * (glass.height - 76) / 5
                width: 10
                height: 2
                color: meter.theme.rail
            }
        }
    }

    Column {
        anchors.bottom: parent.bottom
        width: parent.width

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: meter.known ? meter.value.toFixed(meter.decimals) + " " + meter.unit : "—"
            textFormat: Text.PlainText
            color: meter.theme.ink
            font.family: meter.theme.font
            font.pixelSize: 30 * look.textScale
            font.weight: Font.Bold
        }

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            textFormat: Text.PlainText
            text: meter.label.toUpperCase()
            color: meter.theme.dim
            font.family: meter.theme.font
            font.pixelSize: 18 * look.textScale
            font.letterSpacing: 2
        }
    }
}
