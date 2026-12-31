import QtQuick

// The track and the artist, placed by their baselines: some fonts leave so much room above and
// below a line that stacking them would push the artist into whatever comes next.
Item {
    id: block

    required property Theme theme
    readonly property var player: media.current

    Label {
        id: title

        theme: block.theme
        y: font.pixelSize * 1.1 - baselineOffset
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
        y: title.font.pixelSize * 1.1 + font.pixelSize * 1.6 - baselineOffset
        width: parent.width
        text: block.player ? block.player.artist : "Start something and it appears here."
        color: block.theme.dim
        font.pixelSize: 34
    }
}
