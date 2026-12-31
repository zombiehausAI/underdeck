import QtQuick

// A plugin widget is given "plugin" (its values and actions) and "theme" (the user's look).
Rectangle {
    id: widget

    property var plugin
    property var theme

    radius: theme.corner * 0.75
    color: theme.card

    // The user chooses the tile's size, so the text follows its height.
    Column {
        anchors.centerIn: parent
        scale: Math.min(1, (widget.height - 8) / height, (widget.width - 16) / width)

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "UP FOR"
            color: widget.theme.dim
            font.family: widget.theme.font
            font.pixelSize: 24
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: widget.plugin.values.uptime ?? "…"
            color: widget.theme.ink
            font.family: widget.theme.font
            font.pixelSize: 40
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "Tapped " + (widget.plugin.values.taps ?? 0) + " times"
            color: widget.theme.accent
            font.pixelSize: 22
        }
    }

    MouseArea {
        anchors.fill: parent
        onClicked: widget.plugin.action("tap")
    }
}
