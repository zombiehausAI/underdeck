import QtQuick
import QtQuick.Layouts

RowLayout {
    id: bar

    required property Theme theme
    readonly property var player: media.current
    readonly property real length: player ? player.length : 0

    function time(ms) {
        const s = Math.floor(ms / 1000);
        return Math.floor(s / 60) + ":" + String(s % 60).padStart(2, "0");
    }

    spacing: 28
    opacity: length > 0 ? 1 : 0

    Label {
        theme: bar.theme
        text: bar.time(seek.shown * bar.length)
        color: bar.theme.dim
        font.pixelSize: 26 * look.textScale
    }

    Slide {
        id: seek

        Layout.fillWidth: true
        theme: bar.theme
        live: false
        enabled: bar.player !== null && bar.player.canSeek
        value: bar.length > 0 ? Math.min(1, bar.player.position / bar.length) : 0
        onMoved: at => bar.player.seek(at * bar.length)
    }

    Label {
        theme: bar.theme
        text: bar.time(bar.length)
        color: bar.theme.dim
        font.pixelSize: 26 * look.textScale
    }
}
