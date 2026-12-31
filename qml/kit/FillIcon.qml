import QtQuick

// A shape that fills with rippling liquid to show a level from 0 to 1, with the figure and a
// name under it. It turns to the danger colour and throbs at dangerBelow.
Item {
    id: gauge

    required property var theme
    property real value: 0
    property bool known: true // false shows a dash
    property string label: ""
    property string shape: "heart" // heart, drop, food, tank, or give your own path
    property string path: ({
        heart: "M12 21C5 16 2 12.5 2 8.5C2 5.5 4.5 3 7.5 3C9.4 3 11 4 12 5.5C13 4 14.6 3 16.5 3C19.5 3 22 5.5 22 8.5C22 12.5 19 16 12 21Z",
        drop: "M12 2C12 2 5 10.5 5 15C5 19 8 22 12 22C16 22 19 19 19 15C19 10.5 12 2 12 2Z",
        food: "M12 7C10 5 3.5 5 3.5 12C3.5 17 7 22 10 22C11 22 11.3 21.4 12 21.4C12.7 21.4 13 22 14 22C17 22 20.5 17 20.5 12C20.5 5 14 5 12 7ZM11.4 6.4C11.4 4 12.9 2.2 15.6 1.8L15.9 3C14 3.4 12.9 4.6 12.8 6.4Z",
        tank: "M9 2H15V4H13.5V5.6C16.2 6 18 8.2 18 11V20C18 21.1 17.1 22 16 22H8C6.9 22 6 21.1 6 20V11C6 8.2 7.8 6 10.5 5.6V4H9Z"
    })[shape] ?? ""
    property color tone: theme.accent
    property real dangerBelow: 0.2
    readonly property bool low: known && value <= dangerBelow
    readonly property color shade: low ? theme.danger : tone

    property real shown: known ? Math.max(0, Math.min(1, value)) : 0
    property real ripple: 0

    Behavior on shown { NumberAnimation { duration: 500; easing.type: Easing.OutCubic } }

    Timer {
        interval: 50
        repeat: true
        running: gauge.visible && gauge.known
        onTriggered: {
            gauge.ripple = (gauge.ripple + 0.18) % (Math.PI * 2);
            canvas.requestPaint();
        }
    }

    onShownChanged: canvas.requestPaint()
    onShadeChanged: canvas.requestPaint()

    Canvas {
        id: canvas

        readonly property real side: Math.max(0, Math.min(gauge.width, gauge.height - 70))

        x: (gauge.width - side) / 2
        y: Math.max(0, (gauge.height - 70 - side) / 2)
        width: side
        height: side

        SequentialAnimation on scale {
            running: gauge.low && gauge.visible
            loops: Animation.Infinite
            onStopped: canvas.scale = 1
            NumberAnimation { to: 1.09; duration: 350; easing.type: Easing.OutQuad }
            NumberAnimation { to: 1; duration: 450; easing.type: Easing.InQuad }
        }

        onPaint: {
            const ctx = getContext("2d");
            ctx.reset();
            ctx.scale(width / 24, height / 24);
            ctx.path = gauge.path;
            ctx.fillStyle = Qt.alpha(gauge.shade, 0.12);
            ctx.fill();
            ctx.save();
            ctx.clip();
            // The level runs over the shape's own height, 2 to 22.
            const level = 22 - 20 * gauge.shown;
            for (const [offset, strength] of [[1.9, 0.45], [0, 0.9]]) {
                ctx.beginPath();
                ctx.moveTo(0, 24);
                for (let x = 0; x <= 24; x += 1) {
                    const swell = gauge.shown > 0.01 && gauge.shown < 0.99 ? 0.55 : 0;
                    ctx.lineTo(x, level + swell * Math.sin(x * 0.55 + gauge.ripple + offset));
                }
                ctx.lineTo(24, 24);
                ctx.closePath();
                ctx.fillStyle = Qt.alpha(gauge.shade, strength);
                if (gauge.shown > 0)
                    ctx.fill();
            }
            ctx.restore();
            ctx.path = gauge.path;
            ctx.lineWidth = 0.55;
            ctx.lineJoin = "round";
            ctx.strokeStyle = gauge.shade;
            ctx.stroke();
        }
    }

    // Kept right under the shape, however tall the space.
    Column {
        y: canvas.y + canvas.height + 4
        width: parent.width

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: gauge.known ? Math.round(gauge.value * 100) + "%" : "—"
            color: gauge.low ? gauge.theme.danger : gauge.theme.ink
            font.family: gauge.theme.font
            font.pixelSize: 34 * look.textScale
            font.weight: Font.Bold
        }

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            textFormat: Text.PlainText
            text: gauge.label.toUpperCase()
            color: gauge.theme.dim
            font.family: gauge.theme.font
            font.pixelSize: 18 * look.textScale
            font.letterSpacing: 2
        }
    }
}
