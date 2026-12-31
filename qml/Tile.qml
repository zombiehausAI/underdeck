import QtQuick

// One reading, drawn the way the style likes: a graph beside the value (aurora), a dial or
// bar (cockpit), or a row (paper).
Rectangle {
    id: tile

    required property Theme theme
    required property var reading
    property color tone: theme.accent

    readonly property real share: reading ? Math.min(1, reading.value / reading.ceiling) : 0
    readonly property string value: !reading ? ""
        : reading.value.toFixed(reading.unit === "MB/s" && reading.value < 10 ? 1 : 0)
    readonly property string kind: theme.style === "paper" && width > height * 3 ? "row"
        : theme.style === "cockpit" && height > 260 ? "dial"
        : height < 160 ? "compact" : theme.style === "cockpit" ? "bar" : "spark"

    radius: theme.corner * 0.75
    color: theme.card
    clip: true

    Loader {
        anchors.fill: parent
        sourceComponent: ({ row: row, dial: dial, compact: compact })[tile.kind] ?? plain
    }

    component Name: Label {
        theme: tile.theme
        text: tile.reading ? tile.reading.name.toUpperCase() : ""
        color: tile.theme.dim
        font.pixelSize: 24 * look.textScale
        font.weight: Font.DemiBold
        font.letterSpacing: 2
    }

    component Detail: Label {
        theme: tile.theme
        text: tile.reading ? tile.reading.detail : ""
        color: tile.theme.dim
        font.pixelSize: 23 * look.textScale
    }

    component Value: Row {
        property int size: 58

        spacing: 8

        Label {
            id: number

            theme: tile.theme
            text: tile.value
            font.pixelSize: parent.size * look.textScale
            font.weight: Font.Light
        }

        Label {
            theme: tile.theme
            anchors.baseline: number.baseline
            text: tile.reading ? tile.reading.unit : ""
            color: tile.theme.dim
            font.pixelSize: 26 * look.textScale
        }
    }

    Component {
        id: plain

        Item {
            Name { x: 26; y: 16; width: parent.width - 52 }
            Value { id: figure; x: 26; y: parent.height / 2 - height / 2 - 2 }
            Detail { x: 26; anchors.bottom: parent.bottom; anchors.bottomMargin: 12; width: parent.width - 52 }

            Graph {
                visible: tile.kind === "spark"
                opacity: tile.theme.alpha("graphs")
                reading: tile.reading
                tone: tile.tone
                anchors.right: parent.right
                anchors.rightMargin: 20
                width: Math.max(0, Math.min(parent.width * 0.46, parent.width - figure.width - 62))
                y: 56
                height: Math.max(0, parent.height - 106)
            }

            Rectangle {
                visible: tile.kind === "bar" && width >= 48
                opacity: tile.theme.alpha("graphs")
                anchors.right: parent.right
                anchors.rightMargin: 26
                y: parent.height / 2
                width: Math.max(0, Math.min(parent.width * 0.44, parent.width - figure.width - 68))
                height: 10
                radius: 5
                color: tile.theme.rail

                Rectangle {
                    width: parent.width * tile.share
                    height: parent.height
                    radius: 5
                    color: tile.tone
                }
            }
        }
    }

    // A short tile has room for the words and the value, side by side.
    Component {
        id: compact

        Item {
            Column {
                x: 22
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width - value.width - 56

                Name {
                    width: parent.width
                    fontSizeMode: Text.HorizontalFit
                    minimumPixelSize: 16
                    font.pixelSize: Math.min(24 * look.textScale, value.parent.height * 0.26)
                }
                Detail {
                    width: parent.width
                    fontSizeMode: Text.HorizontalFit
                    minimumPixelSize: 16
                    font.pixelSize: Math.min(23 * look.textScale, value.parent.height * 0.24)
                }
            }

            Value {
                id: value

                anchors.right: parent.right
                anchors.rightMargin: 22
                anchors.verticalCenter: parent.verticalCenter
                size: Math.min(48, parent.height * 0.5 / Math.max(1, look.textScale))
            }
        }
    }

    Component {
        id: dial

        Item {
            id: face

            readonly property real across: Math.min(width - 40, height - 70)

            Name { x: 26; y: 16 }
            Detail {
                anchors.right: parent.right
                anchors.rightMargin: 26
                y: 16
            }

            Ring {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 52 + (face.height - 62 - face.across) / 2
                width: face.across
                height: face.across
                opacity: tile.theme.alpha("graphs")
                share: tile.share
                tone: tile.tone
                rail: tile.theme.rail

                Value { anchors.centerIn: parent; size: 72 }
            }
        }
    }

    Component {
        id: row

        Item {
            Column {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width * 0.46

                Name { width: parent.width; color: tile.theme.ink }
                Detail { width: parent.width }
            }

            Graph {
                x: parent.width * 0.48
                width: parent.width * 0.22
                height: parent.height * 0.66
                anchors.verticalCenter: parent.verticalCenter
                opacity: tile.theme.alpha("graphs")
                reading: tile.reading
                tone: tile.tone
            }

            Value {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                size: Math.min(56, parent.height * 0.6 / Math.max(1, look.textScale))
            }

            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: 2
                color: tile.theme.rail
            }
        }
    }
}
