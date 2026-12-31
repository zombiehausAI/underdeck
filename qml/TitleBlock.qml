import QtQuick

Column {
    id: block

    required property Theme theme
    readonly property var player: media.current

    Label {
        theme: block.theme
        width: parent.width
        text: block.player && block.player.title ? block.player.title : "Nothing playing"
        font.pixelSize: block.theme.style === "cockpit" ? 56 : 72
        font.weight: Font.Bold
        // A long title gets smaller before it is cut off.
        fontSizeMode: Text.HorizontalFit
        minimumPixelSize: 44
    }

    Label {
        theme: block.theme
        width: parent.width
        text: block.player ? block.player.artist : "Start something and it appears here."
        color: block.theme.dim
        font.pixelSize: 34
    }
}
