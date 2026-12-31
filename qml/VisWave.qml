import QtQuick
import QtQuick.Shapes

// The shape of the sound as a line, with a fainter echo of it upside down.
Shape {
    id: shape

    required property Theme theme

    function points(size) {
        const wave = spectrum.wave;
        if (wave.length < 2 || width <= 0 || height <= 8)
            return [Qt.point(0, height / 2), Qt.point(width, height / 2)];
        // Both ends are held to the middle line.
        return wave.map((v, i) => Qt.point(width * i / (wave.length - 1),
            height / 2 - v * size * (height / 2 - 4) * Math.sin(Math.PI * i / (wave.length - 1))));
    }

    preferredRendererType: Shape.CurveRenderer

    ShapePath {
        strokeColor: Qt.alpha(shape.theme.accent, 0.3)
        strokeWidth: 3
        fillColor: "transparent"
        PathPolyline { path: shape.points(-0.6) }
    }

    ShapePath {
        strokeColor: shape.theme.accent
        strokeWidth: 4
        joinStyle: ShapePath.RoundJoin
        capStyle: ShapePath.RoundCap
        fillColor: "transparent"
        PathPolyline { path: shape.points(1) }
    }
}
