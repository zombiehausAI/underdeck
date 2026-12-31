import QtQuick

// The music on a card. A tap offers the styles and the whole screen.
Rectangle {
    id: tile

    required property Theme theme
    signal choose()

    radius: theme.corner * 0.75
    color: theme.card
    clip: true
    Component.onCompleted: spectrum.watch(true)
    Component.onDestruction: spectrum.watch(false)

    Visualiser {
        anchors.fill: parent
        anchors.margins: 14
        theme: tile.theme
    }

    MouseArea {
        anchors.fill: parent
        onClicked: tile.choose()
    }
}
