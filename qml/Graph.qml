import QtQuick
import QtQuick.Shapes

// The last three minutes of a reading.
Shape {
    id: graph

    required property var reading
    required property color tone

    function points() {
        if (!reading || width <= 0 || height <= 4)
            return [];
        const history = reading.history, step = width / 179;
        const start = width - step * (history.length - 1);
        return history.map((v, i) => Qt.point(start + i * step,
            height - 2 - (height - 4) * Math.min(1, v / reading.ceiling)));
    }

    preferredRendererType: Shape.CurveRenderer

    ShapePath {
        strokeColor: graph.tone
        strokeWidth: 3
        fillColor: "transparent"
        PathPolyline { path: graph.points() }
    }
}
