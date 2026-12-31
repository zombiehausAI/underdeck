import QtQuick

// Updates waiting for the system. It only tells; installing is left to the system's own tools.
Rectangle {
    id: tile

    required property Theme theme

    radius: theme.corner * 0.75
    color: theme.card
    clip: true
    Component.onCompleted: sysUpdates.watch(true)
    Component.onDestruction: sysUpdates.watch(false)

    Column {
        x: 16
        width: parent.width - 32
        anchors.verticalCenter: parent.verticalCenter

        Label {
            theme: tile.theme
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: sysUpdates.system > 0 ? sysUpdates.system + (sysUpdates.system === 1 ? " update" : " updates")
                : sysUpdates.system === 0 ? "Up to date" : sysUpdates.checking ? "Checking…" : "Could not check"
            font.pixelSize: Math.min(40, tile.height * 0.3)
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 16
        }

        Label {
            theme: tile.theme
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            visible: sysUpdates.flatpak > 0
            text: "and " + sysUpdates.flatpak + " Flatpak"
            color: tile.theme.dim
            font.pixelSize: 20
        }
    }

    MouseArea {
        anchors.fill: parent
        onClicked: sysUpdates.check()
    }
}
