import QtQuick
import QtQuick.Shapes

Shape {
    id: ring

    required property real share
    required property color tone
    required property color rail
    readonly property real thickness: width * 0.08

    preferredRendererType: Shape.CurveRenderer

    component Arc: ShapePath {
        property real sweep: 360

        strokeWidth: ring.thickness
        fillColor: "transparent"
        capStyle: ShapePath.RoundCap

        PathAngleArc {
            centerX: ring.width / 2
            centerY: ring.height / 2
            radiusX: (ring.width - ring.thickness) / 2
            radiusY: radiusX
            startAngle: -90
            sweepAngle: sweep
        }
    }

    Arc { strokeColor: ring.rail }
    Arc {
        strokeColor: ring.share > 0 ? ring.tone : "transparent"
        sweep: 360 * ring.share
    }
}
