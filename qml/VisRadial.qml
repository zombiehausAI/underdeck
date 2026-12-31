import QtQuick

// The bands as spokes round a circle, low notes at the top, the same on both sides.
Item {
    id: ring

    required property Theme theme
    readonly property real side: Math.min(width, height)
    readonly property real inner: side * 0.22

    Repeater {
        model: 48

        Item {
            required property int index

            x: ring.width / 2
            y: ring.height / 2
            rotation: (index + 0.5) * 7.5

            Rectangle {
                readonly property real level: spectrum.levels[index < 24 ? index : 47 - index] ?? 0

                x: -width / 2
                y: -ring.inner - height
                width: Math.max(2, ring.inner * 0.085)
                height: Math.max(3, (ring.side / 2 - ring.inner) * level)
                radius: width / 2
                color: ring.theme.accent
                antialiasing: true
            }
        }
    }
}
