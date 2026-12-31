import QtQuick

// The players on offer; the one shown is highlighted.
Row {
    id: list

    required property Theme theme

    spacing: 14
    clip: true

    Repeater {
        model: media.names

        Btn {
            required property string modelData
            required property int index

            theme: list.theme
            label: modelData
            width: Math.min(implicitWidth, 260)
            color: index === media.index ? theme.ink : theme.chip
            ink: index === media.index ? theme.background : theme.ink
            onTapped: media.pick(index)
        }
    }
}
