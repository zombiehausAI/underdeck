import QtQuick

// One colour for every light OpenRGB knows, or off; "More" lists its effects and profiles.
Rectangle {
    id: tile

    required property Theme theme
    signal open()
    readonly property var colours: [String(theme.accent), "#ffffff", "#ff2d2d", "#2dff6a",
                                    "#2d6bff", "#b02dff", "#000000", "more"]
    readonly property int columns: width / Math.max(1, height) > 3 ? 8 : 4

    radius: theme.corner * 0.75
    color: theme.card
    clip: true

    Grid {
        id: grid

        readonly property real size: Math.max(0, Math.min((tile.width - 24) / tile.columns,
            (tile.height - (note.visible ? 40 : 16)) / Math.ceil(tile.colours.length / tile.columns)) - 8)

        anchors.centerIn: parent
        anchors.verticalCenterOffset: note.visible ? -12 : 0
        columns: tile.columns
        spacing: 8

        Repeater {
            model: tile.colours

            Rectangle {
                id: dot

                required property string modelData

                width: grid.size
                height: grid.size
                radius: width / 2
                color: modelData === "more" ? tile.theme.rail : modelData
                border.width: 2
                border.color: tile.theme.rail
                scale: tap.pressed ? 0.9 : 1

                Label {
                    theme: tile.theme
                    anchors.centerIn: parent
                    visible: dot.modelData === "#000000" || dot.modelData === "more"
                    text: dot.modelData === "more" ? "More" : "Off"
                    color: "#f4f4f6"
                    font.pixelSize: (Math.max(12, dot.width * 0.3)) * look.textScale
                }

                MouseArea {
                    id: tap

                    anchors.fill: parent
                    onClicked: dot.modelData === "more" ? tile.open() : rgb.set(dot.modelData)
                }
            }
        }
    }

    Label {
        id: note

        theme: tile.theme
        visible: rgb.status !== ""
        width: parent.width - 24
        x: 12
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 8
        horizontalAlignment: Text.AlignHCenter
        text: rgb.status
        color: tile.theme.dim
        font.pixelSize: 18 * look.textScale
    }
}
