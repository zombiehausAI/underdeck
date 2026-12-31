import QtQuick

// Quick actions, side by side. Those the desktop cannot do are left out.
Rectangle {
    id: tile

    required property Theme theme
    readonly property var actions: [
        { show: volume.micReady, on: volume.micMuted, label: volume.micMuted ? "Muted" : "Mic",
          icon: "M12 14a3 3 0 0 0 3-3V5a3 3 0 0 0-6 0v6a3 3 0 0 0 3 3zM17 11a5 5 0 0 1-10 0H5a7 7 0 0 0 6 6.9V21h2v-3.1A7 7 0 0 0 19 11z",
          run: () => volume.toggleMic() },
        { show: true, on: desktop.awake, label: "Awake",
          icon: "M3 8h13v6a5 5 0 0 1-5 5H8a5 5 0 0 1-5-5zM16 9h2a3 3 0 0 1 0 6h-2.200v-2H18a1 1 0 0 0 0-2h-2zM6 2h2v4H6zM11 2h2v4h-2z",
          run: () => desktop.toggleAwake() },
        { show: desktop.canQuiet, on: desktop.quiet, label: "Quiet",
          icon: "M12 3a9 9 0 1 0 9 9 7 7 0 0 1-9-9z", run: () => desktop.toggleQuiet() },
        { show: true, on: false, label: "Lock",
          icon: "M6 10V8a6 6 0 0 1 12 0v2h2v11H4V10zM8 10h8V8a4 4 0 0 0-8 0z", run: () => desktop.lock() },
        { show: desktop.canShoot, on: false, label: "Capture",
          icon: "M9 4h6l2 3h4v13H3V7h4zM12 9a4.500 4.500 0 1 0 0 9 4.500 4.500 0 0 0 0-9z",
          run: () => desktop.screenshot() }
    ].filter(action => action.show)

    radius: theme.corner * 0.75
    color: theme.card

    Row {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 8

        Repeater {
            model: tile.actions

            ActionButton {
                required property var modelData

                theme: tile.theme
                width: (parent.width - 8 * (tile.actions.length - 1)) / tile.actions.length
                height: parent.height
                icon: modelData.icon
                label: modelData.label
                on: modelData.on
                onTapped: modelData.run()
            }
        }
    }
}
