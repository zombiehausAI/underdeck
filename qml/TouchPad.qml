import QtQuick

// A laptop's touchpad: one finger points, two scroll. A tap clicks, a two-finger tap clicks the
// right button, and a tap followed by a slide drags.
Rectangle {
    id: pad

    required property Theme theme
    readonly property int leftButton: 0x110
    readonly property int rightButton: 0x111

    radius: theme.corner * 0.6
    color: "#181a23"
    border.width: 2
    border.color: "#2a2d37"

    function click(code) {
        remote.button(code, true);
        remote.button(code, false);
    }

    Label {
        theme: pad.theme
        anchors.centerIn: parent
        text: "Touchpad"
        color: "#5c6070"
        font.pixelSize: 26 * look.textScale
    }

    MultiPointTouchArea {
        id: area

        property var last: ({}) // where each finger was, by id
        property int count: 0
        property int most: 0
        property real travelled: 0
        property double began: 0
        property double tapped: 0
        property bool dragging: false
        property bool scrolled: false

        function lift(points, meant) {
            for (const point of points) {
                if (last[point.pointId] !== undefined) {
                    delete last[point.pointId];
                    count--;
                }
            }
            if (count > 0)
                return;
            const quick = meant && Date.now() - began < 250 && travelled < 12;
            tapped = 0;
            if (dragging) {
                remote.button(pad.leftButton, false);
            } else if (quick) {
                pad.click(most > 1 ? pad.rightButton : pad.leftButton);
                if (most === 1)
                    tapped = Date.now();
            }
            if (scrolled)
                remote.scrollEnd();
        }

        anchors.fill: parent
        maximumTouchPoints: 2

        onPressed: points => {
            for (const point of points) {
                last[point.pointId] = Qt.point(point.x, point.y);
                if (++count === 1) {
                    began = Date.now();
                    travelled = 0;
                    most = 1;
                    scrolled = false;
                    dragging = began - tapped < 250;
                    if (dragging)
                        remote.button(pad.leftButton, true);
                }
                most = Math.max(most, count);
            }
        }

        onUpdated: points => {
            let dx = 0, dy = 0, moved = 0;
            for (const point of points) {
                const was = last[point.pointId];
                if (was === undefined)
                    continue;
                dx += point.x - was.x;
                dy += point.y - was.y;
                last[point.pointId] = Qt.point(point.x, point.y);
                moved++;
            }
            if (!moved || (!dx && !dy))
                return;
            dx /= moved;
            dy /= moved;
            const distance = Math.hypot(dx, dy);
            travelled += distance;
            if (count > 1) {
                // The page follows the fingers, as it does under a finger on a phone.
                scrolled = true;
                remote.scroll(-dx * 1.5, -dy * 1.5);
            } else if (most === 1) {
                const gain = 1 + Math.min(distance / 10, 2);
                remote.move(dx * gain, dy * gain);
            }
        }

        onReleased: points => lift(points, true)
        onCanceled: points => lift(points, false)
    }
}
