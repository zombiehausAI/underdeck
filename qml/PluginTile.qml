import QtQuick

// Holds a plugin's widget, or says why there is none.
Item {
    id: tile

    required property Theme theme
    required property var plugin

    Loader {
        id: loader

        anchors.fill: parent
        Component.onCompleted: setSource(tile.plugin.widget, { plugin: tile.plugin, theme: tile.theme })
    }

    Rectangle {
        anchors.fill: parent
        visible: tile.plugin.error !== "" || loader.status === Loader.Error
        radius: tile.theme.corner * 0.75
        color: tile.theme.sheet

        Label {
            theme: tile.theme
            anchors.fill: parent
            anchors.margins: 16
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: tile.plugin.name + ": " + (tile.plugin.error || "its widget has an error.")
            color: "#f4f4f6"
            opacity: 1
            font.pixelSize: 22 * look.textScale
        }
    }
}
