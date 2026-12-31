import QtQuick

// Columns of lights, as on a hi-fi, each with its highest point left hanging for a moment.
Row {
    id: dots

    required property Theme theme
    readonly property int steps: 10

    spacing: 4

    Repeater {
        model: 16

        Item {
            id: column

            required property int index
            // Sixteen columns out of the twenty-four bands.
            readonly property real level: spectrum.levels[Math.floor(index * 24 / 16)] ?? 0
            property real peak: 0
            readonly property real step: height / dots.steps

            width: (dots.width - 15 * dots.spacing) / 16
            height: dots.height
            onLevelChanged: peak = Math.max(level, peak - 0.025)

            Repeater {
                model: dots.steps

                Rectangle {
                    required property int index // from the floor up
                    readonly property bool lit: index < Math.round(column.level * dots.steps)
                    readonly property bool held: index === Math.ceil(column.peak * dots.steps) - 1

                    y: column.height - (index + 1) * column.step
                    width: column.width
                    height: Math.max(2, column.step - 3)
                    radius: 2
                    color: held ? dots.theme.ink : lit ? dots.theme.accent : dots.theme.rail
                }
            }
        }
    }
}
