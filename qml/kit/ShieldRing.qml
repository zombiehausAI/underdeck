import QtQuick
import QtQuick.Shapes

// Four quarters around a ship, each from 0 to 1, in the order front, right, back, left.
Item {
    id: ring

    required property var theme
    property var levels: [0, 0, 0, 0]
    property color tone: theme.accent

    readonly property real size: Math.min(width, height)

    Item {
        anchors.centerIn: parent
        width: ring.size
        height: ring.size

        Repeater {
            model: 4 // a fixed count, so a new reading does not rebuild the quarters

            Shape {
                id: quarter

                required property int index
                readonly property real level: ring.levels[index] ?? 0

                anchors.fill: parent
                preferredRendererType: Shape.CurveRenderer

                ShapePath {
                    fillColor: "transparent"
                    strokeColor: quarter.level <= 0.01 ? ring.theme.rail
                        : Qt.alpha(quarter.level < 0.25 ? ring.theme.danger : ring.tone, 0.2 + 0.8 * quarter.level)
                    strokeWidth: ring.size * (0.035 + 0.05 * quarter.level)
                    capStyle: ShapePath.RoundCap
                    PathAngleArc {
                        centerX: ring.size / 2; centerY: ring.size / 2
                        radiusX: ring.size * 0.42; radiusY: ring.size * 0.42
                        startAngle: -130 + quarter.index * 90; sweepAngle: 80
                    }
                }
            }
        }

        // Which way is forward.
        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                fillColor: ring.theme.chip
                strokeColor: ring.theme.dim
                strokeWidth: 2
                startX: ring.size * 0.5; startY: ring.size * 0.3
                PathLine { x: ring.size * 0.64; y: ring.size * 0.68 }
                PathLine { x: ring.size * 0.5; y: ring.size * 0.6 }
                PathLine { x: ring.size * 0.36; y: ring.size * 0.68 }
                PathLine { x: ring.size * 0.5; y: ring.size * 0.3 }
            }
        }
    }
}
