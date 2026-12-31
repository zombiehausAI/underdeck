import QtQuick

// The widgets the user chose for this plugin, sharing the space given. The music gets a part
// of its own, above or beside the rest, and the rest form whatever grid suits their shape.
Item {
    id: tray

    required property var theme
    required property var plugin
    property int spacing: 16

    readonly property bool music: plugin.widgets.indexOf("media") >= 0
    readonly property var others: plugin.widgets.filter(kind => kind !== "media")
    readonly property bool stacked: height >= width
    // How much of the long side the music takes when there is anything beside it.
    readonly property real share: !music ? 0 : others.length === 0 ? 1 : others.length === 1 ? 0.6 : 0.52

    readonly property real restX: stacked || !music ? 0 : width * share + spacing
    readonly property real restY: stacked && music ? height * share + spacing : 0
    readonly property real restWidth: width - restX
    readonly property real restHeight: height - restY

    // Tiles look best about twice as wide as they are high.
    readonly property int columns: {
        let best = 1, miss = Infinity;
        for (let n = 1; n <= others.length; ++n) {
            const rows = Math.ceil(others.length / n);
            const shape = Math.abs(Math.log((restWidth / n) / (restHeight / rows) / 2));
            if (shape < miss) {
                best = n;
                miss = shape;
            }
        }
        return best;
    }
    readonly property int rows: Math.ceil(others.length / columns)

    Widget {
        visible: tray.music
        theme: tray.theme
        kind: tray.music ? "media" : ""
        width: tray.stacked ? tray.width : tray.width * tray.share
        height: tray.stacked ? tray.height * tray.share : tray.height
    }

    Repeater {
        model: tray.others

        Widget {
            required property string modelData
            required property int index
            readonly property int row: Math.floor(index / tray.columns)
            // A last row that is not full stretches to fill the width.
            readonly property int inRow: row === tray.rows - 1
                ? tray.others.length - row * tray.columns : tray.columns

            theme: tray.theme
            kind: modelData
            width: (tray.restWidth - tray.spacing * (inRow - 1)) / inRow
            height: (tray.restHeight - tray.spacing * (tray.rows - 1)) / tray.rows
            x: tray.restX + (index - row * tray.columns) * (width + tray.spacing)
            y: tray.restY + row * (height + tray.spacing)
        }
    }
}
