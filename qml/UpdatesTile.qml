import QtQuick

// Updates waiting for the system. It only tells; a tap opens the system's own tool for
// installing them when there is something to install, and otherwise looks again.
Rectangle {
    id: tile

    required property Theme theme

    radius: theme.corner * 0.75
    color: theme.card
    clip: true
    readonly property bool waiting: sysUpdates.system > 0 || sysUpdates.flatpak > 0 || sysUpdates.notes.length > 0
    readonly property bool opens: waiting && sysUpdates.installer !== ""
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
                : sysUpdates.system === 0 ? (sysUpdates.notes.length ? "No packages" : "Up to date") : sysUpdates.checking ? "Checking…" : "Could not check"
            font.pixelSize: (Math.min(40, tile.height * 0.3)) * look.textScale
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
            font.pixelSize: 20 * look.textScale
        }

        // What arch-check-updates found: AUR updates, news, newer helper commands.
        Repeater {
            model: sysUpdates.notes.slice(0, Math.max(0, Math.floor((tile.height - 80) / 26)))

            Label {
                required property string modelData

                theme: tile.theme
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: modelData.replace("(s)", modelData.startsWith("1 ") ? "" : "s")
                color: tile.theme.accent
                font.pixelSize: 20 * look.textScale
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        onClicked: tile.opens ? sysUpdates.openInstaller() : sysUpdates.check()
        onPressAndHold: sysUpdates.check()
    }
}
