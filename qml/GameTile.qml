import QtQuick

// The game being played, with its artwork and how long it has been running.
Rectangle {
    id: tile

    required property Theme theme
    readonly property var game: games.running

    radius: theme.corner * 0.75
    color: theme.card
    clip: true

    Image {
        id: art

        width: Math.min(parent.height * 0.7, parent.width * 0.35)
        height: parent.height
        source: tile.game.art ? "file://" + encodeURI(tile.game.art) : ""
        fillMode: Image.PreserveAspectCrop
        opacity: tile.theme.alpha("art")
    }

    Column {
        anchors.verticalCenter: parent.verticalCenter
        x: art.source.toString() ? art.width + 20 : 26
        width: parent.width - x - 20

        Label {
            theme: tile.theme
            text: games.gameMode ? "PLAYING · GAMEMODE" : "PLAYING"
            color: tile.theme.accent
            font.pixelSize: 22 * look.textScale
            font.weight: Font.DemiBold
            font.letterSpacing: 2
        }

        Label {
            theme: tile.theme
            width: parent.width
            text: tile.game.name ?? ""
            wrapMode: Text.WordWrap
            maximumLineCount: 2
            font.pixelSize: (Math.min(34, tile.height * 0.22)) * look.textScale
            font.weight: Font.Bold
        }

        Label {
            theme: tile.theme
            readonly property int minutes: tile.game.minutes ?? 0
            text: (minutes < 60 ? minutes + " min" : Math.floor(minutes / 60) + " h " + minutes % 60 + " min")
                + (friends.achievements ? " · " + friends.achievements + " achievements" : "")
            color: tile.theme.dim
            font.pixelSize: 23 * look.textScale
        }
    }
}
