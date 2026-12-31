import QtQuick

// The backlight of the screen the dashboard is on.
Rectangle {
    id: tile

    required property Theme theme

    radius: theme.corner * 0.75
    color: theme.card
    clip: true
    Component.onCompleted: brightness.refresh()

    Label {
        theme: tile.theme
        anchors.centerIn: parent
        width: Math.min(implicitWidth, parent.width - 24)
        visible: !brightness.ready
        text: "No brightness control"
        color: tile.theme.dim
        font.pixelSize: 22 * look.textScale
    }

    Icon {
        id: sun

        x: 20
        anchors.verticalCenter: parent.verticalCenter
        visible: brightness.ready
        path: "M12 7a5 5 0 1 0 0 10 5 5 0 0 0 0-10zM11 1h2v4h-2zM11 19h2v4h-2zM1 11h4v2H1zM19 11h4v2h-4zM4.200 5.600l1.400-1.400 2.800 2.800L7 8.400zM15.600 17l1.400-1.400 2.800 2.800-1.400 1.400zM4.200 18.400L7 15.600 8.400 17l-2.800 2.800zM15.600 7l2.800-2.800 1.400 1.400L17 8.400z"
        color: tile.theme.ink
        size: 34
    }

    Slide {
        anchors.left: sun.right
        anchors.leftMargin: 20
        anchors.right: figure.left
        anchors.rightMargin: 16
        anchors.verticalCenter: parent.verticalCenter
        height: Math.min(80, parent.height)
        visible: brightness.ready
        theme: tile.theme
        value: brightness.level
        onMoved: at => brightness.set(at)
    }

    Label {
        id: figure

        theme: tile.theme
        anchors.right: parent.right
        anchors.rightMargin: 16
        anchors.verticalCenter: parent.verticalCenter
        visible: brightness.ready
        text: Math.round(brightness.level * 100) + " %"
        font.pixelSize: 22 * look.textScale
    }
}
