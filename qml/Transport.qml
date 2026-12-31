import QtQuick

Row {
    id: transport

    required property Theme theme
    readonly property var player: media.current

    spacing: 36

    Btn {
        anchors.verticalCenter: parent.verticalCenter
        theme: transport.theme
        icon: "M6 5h2v14H6zM20 5v14L9 12z"
        enabled: transport.player !== null && transport.player.canPrevious
        onTapped: transport.player.previous()
    }

    Btn {
        theme: transport.theme
        implicitWidth: 132
        implicitHeight: 132
        color: theme.accent
        ink: theme.accentInk
        iconSize: 60
        icon: transport.player && transport.player.playing ? "M7 5h4v14H7zM13 5h4v14h-4z" : "M8 5l12 7-12 7z"
        enabled: transport.player !== null
        onTapped: transport.player.playPause()
    }

    Btn {
        anchors.verticalCenter: parent.verticalCenter
        theme: transport.theme
        icon: "M16 5h2v14h-2zM4 5l11 7-11 7z"
        enabled: transport.player !== null && transport.player.canNext
        onTapped: transport.player.next()
    }

    // This player's own volume, apart from the system's.
    Column {
        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(260, transport.width - 448)
        visible: width >= 120 && transport.player !== null && transport.player.volume >= 0

        Label {
            theme: transport.theme
            width: parent.width
            text: transport.player ? transport.player.name + " volume" : ""
            color: transport.theme.dim
            font.pixelSize: 20 * look.textScale
        }

        Slide {
            width: parent.width
            height: 60
            theme: transport.theme
            value: transport.player ? Math.max(0, Math.min(1, transport.player.volume)) : 0
            onMoved: at => transport.player.setVolume(at)
        }
    }
}
