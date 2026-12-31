import QtQuick

// The notes; tap to write.
Rectangle {
    id: tile

    required property Theme theme
    signal open()

    radius: theme.corner * 0.75
    color: theme.card
    clip: true

    Label {
        theme: tile.theme
        anchors.centerIn: parent
        visible: notes.text.trim() === ""
        text: "Tap to write a note"
        color: tile.theme.dim
        font.pixelSize: 22 * look.textScale
    }

    Text {
        anchors.fill: parent
        anchors.margins: 16
        text: notes.text
        textFormat: Text.PlainText
        wrapMode: Text.Wrap
        elide: Text.ElideRight
        color: tile.theme.ink
        opacity: tile.theme.alpha("text")
        font.family: tile.theme.font
        font.pixelSize: 22 * look.textScale
    }

    MouseArea {
        anchors.fill: parent
        onClicked: tile.open()
    }
}
