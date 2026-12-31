import QtQuick

// Clips, markers, the chat modes, and what the stream is called.
Item {
    id: controls

    required property Theme theme
    signal ask(string what) // "title", "category", "announce" or "raid"

    TwitchClip { id: clipper }

    Grid {
        id: grid

        readonly property real cellWidth: (width - 2 * spacing) / 3
        readonly property real cellHeight: (controls.height - 3 * spacing) / 4

        width: parent.width
        columns: 3
        spacing: 10

        Repeater {
            // On someone else's channel only what a moderator may do is offered.
            model: all.filter(one => twitch.own || ["marker", "raid", "cancel", "title", "category"].indexOf(one.key) < 0)
            readonly property var all: [
                { key: "clip", label: "Clip that", icon: "M4 7h11v10H4zM17 10l4-3v10l-4-3z" },
                { key: "marker", label: "Marker", icon: "M6 3h12v18l-6-4-6 4z" },
                { key: "shield", label: "Shield mode", icon: "M12 2l8 3v6c0 5-3.500 9.500-8 11-4.500-1.500-8-6-8-11V5z" },
                { key: "slow", label: "Slow chat", icon: "M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18zM11 7h2v5l4 2-1 1.700-5-2.700z" },
                { key: "followers", label: "Followers only", icon: "M12 21l-8-8a5 5 0 0 1 8-6 5 5 0 0 1 8 6z" },
                { key: "subscribers", label: "Subs only", icon: "M12 2l3 6.500 7 .800-5.200 4.800 1.400 7L12 17.500 5.800 21l1.400-7L2 9.300l7-.800z" },
                { key: "emotes", label: "Emotes only", icon: "M12 2a10 10 0 1 0 0 20 10 10 0 0 0 0-20zM8.500 8a1.500 1.500 0 1 1 0 3 1.500 1.500 0 0 1 0-3zM15.500 8a1.500 1.500 0 1 1 0 3 1.500 1.500 0 0 1 0-3zM7 14h10a5 4 0 0 1-10 0z" },
                { key: "announce", label: "Announce", icon: "M3 9v6h4l7 5V4L7 9zM17 9a4 4 0 0 1 0 6z" },
                { key: "raid", label: "Raid", icon: "M3 11h13l-5-5 1.500-1.500L20 12l-7.500 7.500L11 18l5-5H3z" },
                { key: "title", label: "Title", icon: "M5 4h14v4h-2V6h-4v12h2v2H9v-2h2V6H7v2H5z" },
                { key: "category", label: "Category", icon: "M3 3h8v8H3zM13 3h8v8h-8zM3 13h8v8H3zM13 13h8v8h-8z" },
                { key: "cancel", label: "Cancel raid", icon: "M6 4.600L12 10.600l6-6L19.400 6l-6 6 6 6-1.400 1.400-6-6-6 6L4.600 18l6-6-6-6z" }
            ]

            Rectangle {
                required property var modelData
                readonly property bool toggles: ["shield", "slow", "followers", "subscribers", "emotes"]
                    .indexOf(modelData.key) >= 0

                width: grid.cellWidth
                height: grid.cellHeight
                radius: controls.theme.corner * 0.6
                color: "#1b1d26"
                opacity: modelData.key === "clip" && !clipper.possible ? 0.4 : 1

                ActionButton {
                    anchors.fill: parent
                    theme: controls.theme
                    icon: parent.modelData.icon
                    label: parent.modelData.label
                    on: parent.toggles && twitch.modes[parent.modelData.key] === true
                    onTapped: {
                        const key = parent.modelData.key;
                        if (key === "clip")
                            clipper.take();
                        else if (key === "marker")
                            twitch.marker();
                        else if (key === "cancel")
                            twitch.cancelRaid();
                        else if (parent.toggles)
                            twitch.setMode(key, !on);
                        else
                            controls.ask(key);
                    }
                }
            }
        }
    }
}
