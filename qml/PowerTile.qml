import QtQuick

// Sleep, restart, shut down and log out. A tap does nothing: each has to be held.
Rectangle {
    id: tile

    required property Theme theme
    property bool hint: false
    readonly property var choices: [
        { label: "Sleep", icon: "M12 3a9 9 0 1 0 9 9 7 7 0 0 1-9-9z", run: () => desktop.suspend() },
        { label: "Restart", icon: "M12 4a8 8 0 1 0 8 8h-2.500a5.500 5.500 0 1 1-1.600-3.900L13 11h7V4l-2.300 2.300A8 8 0 0 0 12 4z",
          run: () => desktop.restart() },
        { label: "Shut down", icon: "M11 2h2v10h-2zM7 4.500l1 1.700a7 7 0 1 0 8 0l1-1.700a9 9 0 1 1-10 0z",
          run: () => desktop.shutDown() },
        { label: "Log out", icon: "M4 3h9v5h-2V5H6v14h5v-3h2v5H4zM16 8l5 4-5 4v-3h-7v-2h7z",
          run: () => desktop.logOut() }
    ]

    radius: theme.corner * 0.75
    color: theme.card

    Timer {
        id: fade

        interval: 1500
        onTriggered: tile.hint = false
    }

    Grid {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 8
        // Two by two where four in a row would cut the words short.
        columns: tile.width < 400 * look.textScale && tile.height >= 92 ? 2 : 4

        Repeater {
            model: tile.choices

            ActionButton {
                required property var modelData

                theme: tile.theme
                width: (tile.width - 16 - 8 * (parent.columns - 1)) / parent.columns
                height: (tile.height - 16 - 8 * (4 / parent.columns - 1)) / (4 / parent.columns)
                beside: parent.columns === 2
                icon: modelData.icon
                label: tile.hint ? "Hold" : modelData.label
                onTapped: {
                    tile.hint = true;
                    fade.restart();
                }
                onHeld: modelData.run()
            }
        }
    }
}
