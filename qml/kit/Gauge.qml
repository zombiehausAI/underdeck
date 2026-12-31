import QtQuick
import QtQuick.Shapes

// A dial: a glowing arc with ticks, the number in the middle, and colours that warn.
Item {
    id: gauge

    required property var theme
    property real value: 0
    property real from: 0
    property real to: 100
    property string label: ""
    property string unit: ""
    property int decimals: 0
    property color tone: theme.accent
    property real warnAt: NaN
    property real dangerAt: NaN
    property bool lowIsBad: false // fuel warns when it falls, heat when it rises

    function past(limit) {
        return !isNaN(limit) && (lowIsBad ? value <= limit : value >= limit);
    }

    readonly property color shade: past(dangerAt) ? theme.danger : past(warnAt) ? theme.warning : tone
    // The arc glides to a new value.
    property real shown: Math.max(0, Math.min(1, (value - from) / (to - from || 1)))
    readonly property real size: Math.min(width, height)
    readonly property real thick: size * 0.075
    readonly property real arc: size / 2 - thick

    Behavior on shown { NumberAnimation { duration: 220; easing.type: Easing.OutCubic } }

    Item {
        anchors.centerIn: parent
        width: gauge.size
        height: gauge.size

        Repeater {
            model: 28

            Item {
                required property int index

                anchors.centerIn: parent
                width: 3
                height: (gauge.arc - gauge.thick) * 2
                rotation: -135 + index * 10

                Rectangle {
                    width: parent.width
                    height: index % 9 === 0 ? gauge.thick * 0.9 : gauge.thick * 0.45
                    color: index / 27 <= gauge.shown ? gauge.shade : gauge.theme.rail
                    opacity: 0.8
                }
            }
        }

        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                fillColor: "transparent"
                strokeColor: gauge.theme.rail
                strokeWidth: gauge.thick
                capStyle: ShapePath.FlatCap
                PathAngleArc {
                    centerX: gauge.size / 2; centerY: gauge.size / 2
                    radiusX: gauge.arc; radiusY: gauge.arc
                    startAngle: 135; sweepAngle: 270
                }
            }

            // The glow is a wider, faint copy under the arc.
            ShapePath {
                fillColor: "transparent"
                strokeColor: Qt.alpha(gauge.shade, 0.22)
                strokeWidth: gauge.thick * 1.9
                capStyle: ShapePath.FlatCap
                PathAngleArc {
                    centerX: gauge.size / 2; centerY: gauge.size / 2
                    radiusX: gauge.arc; radiusY: gauge.arc
                    startAngle: 135; sweepAngle: 270 * gauge.shown
                }
            }

            ShapePath {
                fillColor: "transparent"
                strokeColor: gauge.shade
                strokeWidth: gauge.thick
                capStyle: ShapePath.FlatCap
                PathAngleArc {
                    centerX: gauge.size / 2; centerY: gauge.size / 2
                    radiusX: gauge.arc; radiusY: gauge.arc
                    startAngle: 135; sweepAngle: 270 * gauge.shown
                }
            }
        }

        Column {
            anchors.centerIn: parent

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: gauge.value.toFixed(gauge.decimals)
                color: gauge.theme.ink
                font.family: gauge.theme.font
                font.pixelSize: (gauge.size * 0.22) * look.textScale
                font.weight: Font.Bold
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: text !== ""
                text: gauge.unit
                textFormat: Text.PlainText
                color: gauge.theme.dim
                font.family: gauge.theme.font
                font.pixelSize: (gauge.size * 0.08) * look.textScale
            }
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: gauge.thick
            text: gauge.label.toUpperCase()
            textFormat: Text.PlainText
            color: gauge.shade
            font.family: gauge.theme.font
            font.pixelSize: (gauge.size * 0.08) * look.textScale
            font.letterSpacing: 2
        }
    }
}
