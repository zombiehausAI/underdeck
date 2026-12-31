import QtQuick
import QtQuick.Shapes

// An icon drawn from an SVG path on a 24 by 24 grid.
Shape {
    id: icon

    property alias path: svg.path
    property color color: "white"
    property real size: 48

    width: 24
    height: 24
    scale: size / 24
    preferredRendererType: Shape.CurveRenderer

    ShapePath {
        fillColor: icon.color
        strokeColor: "transparent"
        PathSvg { id: svg }
    }
}
