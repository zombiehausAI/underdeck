import QtQuick

// A bar for each band of pitch, standing on the floor or growing both ways from the middle.
Row {
    id: bars

    required property Theme theme
    property bool mirrored: false

    spacing: 4

    Repeater {
        model: 24

        Item {
            required property int index

            width: (bars.width - 23 * bars.spacing) / 24
            height: bars.height

            Rectangle {
                y: bars.mirrored ? (parent.height - height) / 2 : parent.height - height
                width: parent.width
                height: Math.max(4, parent.height * (spectrum.levels[index] ?? 0))
                radius: bars.mirrored ? width / 2 : Math.min(4, width / 2)
                color: bars.theme.accent
            }
        }
    }
}
