import QtQuick
import QtQuick.Layouts

// The music in any space: what is playing, the buttons and the volume. It is drawn at one
// width and shrunk to fit; a tall space gets the cover as well.
Item {
    id: panel

    required property Theme theme

    readonly property var player: media.current
    readonly property bool covered: height / Math.max(1, width) > 1.15

    Column {
        anchors.centerIn: parent
        width: 480
        scale: Math.min(1.4, panel.width / width, panel.height / Math.max(1, height))
        spacing: 14

        CoverArt {
            visible: panel.covered
            theme: panel.theme
            anchors.horizontalCenter: parent.horizontalCenter
            width: 260
            height: 260
        }

        Label {
            theme: panel.theme
            x: 16
            width: parent.width - 32
            horizontalAlignment: Text.AlignHCenter
            text: panel.player && panel.player.title ? panel.player.title : "Nothing playing"
            font.pixelSize: 34 * look.textScale
            font.weight: Font.Bold
        }

        Label {
            theme: panel.theme
            x: 16
            width: parent.width - 32
            horizontalAlignment: Text.AlignHCenter
            text: panel.player ? panel.player.artist : ""
            color: panel.theme.dim
            font.pixelSize: 26 * look.textScale
        }

        // Narrower than a player's own volume needs, so only the buttons show.
        Transport {
            theme: panel.theme
            anchors.horizontalCenter: parent.horizontalCenter
            width: 412
        }

        RowLayout {
            x: 16
            width: parent.width - 32
            visible: volume.ready
            spacing: 16

            Btn {
                theme: panel.theme
                icon: volume.muted
                    ? "M4 9h4l5-4v14l-5-4H4zM15.5 10l1-1 2 2 2-2 1 1-2 2 2 2-1 1-2-2-2 2-1-1 2-2z"
                    : "M4 9h4l5-4v14l-5-4H4zM16 8c2 2 2 6 0 8l-1-1c1.4-1.5 1.4-4.5 0-6z"
                onTapped: volume.toggleMute()
            }

            Slide {
                Layout.fillWidth: true
                theme: panel.theme
                value: Math.min(1, volume.level)
                onMoved: at => volume.setLevel(at)
            }

            Btn {
                theme: panel.theme
                icon: "M5 3h2v10h2v4H7v4H5v-4H3v-4h2zM11 3h2v4h2v4h-2v10h-2V11H9V7h2zM17 3h2v10h2v4h-2v4h-2v-4h-2v-4h2z"
                onTapped: pluginScreen.ask("mixer")
            }
        }
    }
}
