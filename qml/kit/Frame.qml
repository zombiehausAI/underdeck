import QtQuick
import QtQuick.Shapes

// A panel with cut corners and a heading. Its children sit below the heading.
Item {
    id: frame

    required property var theme
    property string title: ""
    property color tone: theme.accent
    default property alias content: inside.data

    readonly property real cut: 24

    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            fillColor: frame.theme.card
            strokeColor: Qt.alpha(frame.tone, 0.45)
            strokeWidth: 2
            startX: frame.cut; startY: 1
            PathLine { x: frame.width - 1; y: 1 }
            PathLine { x: frame.width - 1; y: frame.height - frame.cut }
            PathLine { x: frame.width - frame.cut; y: frame.height - 1 }
            PathLine { x: 1; y: frame.height - 1 }
            PathLine { x: 1; y: frame.cut }
            PathLine { x: frame.cut; y: 1 }
        }
    }

    Text {
        x: frame.cut
        y: 14
        visible: frame.title !== ""
        text: frame.title.toUpperCase()
        textFormat: Text.PlainText
        color: frame.tone
        font.family: frame.theme.font
        font.pixelSize: 22 * look.textScale
        font.letterSpacing: 3
    }

    Item {
        id: inside

        anchors.fill: parent
        anchors.margins: 18
        anchors.topMargin: frame.title !== "" ? 52 : 18
    }
}
