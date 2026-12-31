import QtQuick

// A few lines, each with a bar: drives, downloads. Tap for all of them.
Rectangle {
    id: tile

    required property Theme theme
    required property var source // has rows and watch()
    property string empty: ""
    signal open()

    readonly property int line: Math.round(52 * Math.max(1, look.textScale))
    readonly property int fit: Math.max(1, Math.floor((height - 12) / line))

    radius: theme.corner * 0.75
    color: theme.card
    clip: true

    Component.onCompleted: source.watch(true)
    Component.onDestruction: source.watch(false)

    Label {
        theme: tile.theme
        anchors.centerIn: parent
        visible: tile.source.rows.length === 0
        text: tile.empty
        color: tile.theme.dim
        font.pixelSize: 22 * look.textScale
    }

    Column {
        x: 16
        width: parent.width - 32
        anchors.verticalCenter: parent.verticalCenter

        Repeater {
            model: Math.min(tile.fit, tile.source.rows.length)

            Item {
                id: entry

                required property int index
                readonly property var row: tile.source.rows[index] ?? ({ title: "", detail: "", share: 0 })

                width: parent.width
                height: tile.line

                Label {
                    id: name

                    theme: tile.theme
                    y: 4
                    width: parent.width - figure.width - 12
                    text: entry.row.title
                    font.pixelSize: 22 * look.textScale
                }

                Label {
                    id: figure

                    theme: tile.theme
                    anchors.baseline: name.baseline
                    anchors.right: parent.right
                    width: Math.min(implicitWidth, parent.width * 0.6)
                    text: tile.width < 420 * look.textScale ? entry.row.short : entry.row.detail
                    color: tile.theme.dim
                    font.pixelSize: 18 * look.textScale
                }

                Rectangle {
                    y: entry.height - 14
                    width: parent.width
                    height: 6
                    radius: 3
                    color: tile.theme.rail

                    Rectangle {
                        width: parent.width * Math.min(1, entry.row.share)
                        height: parent.height
                        radius: 3
                        color: tile.theme.accent
                    }
                }
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        onClicked: tile.open()
    }
}
