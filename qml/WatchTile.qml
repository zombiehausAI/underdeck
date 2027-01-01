import QtQuick

// A Twitch channel in a card. It plays here when the card is big enough for Twitch's player,
// and opens to the whole screen with its chat.
Rectangle {
    id: tile

    required property Theme theme
    signal open()

    readonly property var watch: twitch.watch
    readonly property bool ready: webEngine.state === "ready"
    readonly property bool roomy: width >= 400 && height >= 380 // Twitch's least is 400 by 300
    readonly property bool held: webEngine.stopInGames && (games.running.name ?? "") !== ""
    property bool playing: false
    readonly property bool buttons: height > 240 // smaller, the whole card opens the view

    radius: theme.corner * 0.75
    color: theme.card
    clip: true

    function expand() {
        playing = false; // one player at a time
        open();
    }

    Timer {
        interval: 120000
        running: tile.visible && !tile.playing
        repeat: true
        triggeredOnStart: true
        onTriggered: tile.watch.refresh()
    }

    MouseArea {
        anchors.fill: parent
        onClicked: tile.expand()
    }

    Loader {
        id: screen

        width: parent.width
        height: parent.height - 80
        active: tile.playing && tile.ready && tile.roomy && !tile.held && tile.visible
        visible: active
        onActiveChanged: {
            if (active)
                setSource("web/Player.qml", {
                    channel: Qt.binding(() => tile.watch.login),
                    sound: Qt.binding(() => webEngine.sound)
                });
            else
                source = "";
        }
    }

    Column {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: tile.buttons ? -40 : 0
        width: parent.width - 32
        spacing: 4
        visible: !screen.active

        Label {
            theme: tile.theme
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            text: tile.watch.login ? tile.watch.name : "Twitch viewer"
            font.pixelSize: Math.min(32, tile.height * 0.25) * look.textScale
        }

        Label {
            theme: tile.theme
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            visible: tile.height > 110
            color: tile.theme.dim
            text: tile.held && tile.playing ? "Stopped while you play"
                : tile.watch.followState === "ok" ? tile.watch.following.length + " live"
                : "Twitch viewer"
            font.pixelSize: 22 * look.textScale
        }
    }

    Row {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 4
        spacing: 12
        visible: tile.buttons

        Btn {
            theme: tile.theme
            fixed: true
            visible: tile.ready && tile.roomy && tile.watch.login !== ""
            label: tile.playing ? "Stop" : "Watch here"
            color: tile.theme.chip
            ink: tile.theme.ink
            onTapped: tile.playing = !tile.playing
        }

        Btn {
            theme: tile.theme
            fixed: true
            label: "Full screen"
            color: tile.theme.chip
            ink: tile.theme.ink
            onTapped: tile.expand()
        }
    }
}
