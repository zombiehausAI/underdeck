import QtQuick

// The photo frame; tap to see it large.
Rectangle {
    id: tile

    required property Theme theme
    signal open()

    radius: theme.corner * 0.75
    color: theme.card
    Component.onCompleted: photos.watch(true)
    Component.onDestruction: photos.watch(false)

    Image {
        anchors.fill: parent
        anchors.margins: 6
        source: photos.current
        sourceSize.width: 800
        autoTransform: true // as the camera was held
        fillMode: Image.PreserveAspectFit
        asynchronous: true
    }

    Label {
        theme: tile.theme
        anchors.centerIn: parent
        visible: photos.current.toString() === ""
        text: "Tap to choose pictures"
        color: tile.theme.dim
        font.pixelSize: 22 * look.textScale
    }

    MouseArea {
        anchors.fill: parent
        onClicked: tile.open()
    }
}
