import QtQuick

// The picture, or what is needed before there can be one.
Rectangle {
    id: screen

    required property Theme theme
    property bool playing: false // false puts the player away altogether
    property bool signingIn: false
    readonly property var watch: twitch.watch
    readonly property bool ready: webEngine.state === "ready"
    readonly property bool held: webEngine.stopInGames && (games.running.name ?? "") !== ""

    color: "black"

    Loader {
        id: player

        anchors.fill: parent
        readonly property bool wanted: screen.playing && screen.ready && !screen.signingIn && !screen.held
            && screen.watch.login !== ""
        onWantedChanged: load()
        Component.onCompleted: load()

        function load() {
            if (screen.signingIn)
                source = "web/SignIn.qml";
            else if (wanted)
                setSource("web/Player.qml", {
                    channel: Qt.binding(() => screen.watch.login),
                    sound: Qt.binding(() => webEngine.sound)
                });
            else
                source = "";
        }

        Connections {
            target: screen
            function onSigningInChanged() {
                player.load();
            }
        }
    }

    Column {
        anchors.centerIn: parent
        width: Math.min(900, parent.width - 48)
        spacing: 24
        visible: player.status !== Loader.Ready

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            color: "#f4f4f6"
            font.family: screen.theme.font
            font.pixelSize: 28 * look.textScale
            text: webEngine.status !== "" ? webEngine.status
                : ({ missing: "Watching needs the video player, an extra download of about 100 MB.",
                     outdated: "This version of Underdeck needs the video player downloaded again.",
                     restart: "The video player is added. Restart Underdeck to finish.",
                     busy: "Downloading…",
                     crashed: "Underdeck closed unexpectedly with the video player, so it was left out.",
                     unavailable: "Install Qt WebEngine from your system to watch from a source build." })[webEngine.state]
                ?? (screen.held ? "Stopped while you play"
                    : screen.watch.login === "" ? "Choose a channel to watch" : "")
        }

        Choice {
            theme: screen.theme
            anchors.horizontalCenter: parent.horizontalCenter
            visible: ["missing", "outdated", "crashed"].indexOf(webEngine.state) >= 0
            label: webEngine.state === "crashed" ? "Try again" : "Add the video player"
            on: true
            onTapped: webEngine.state === "crashed" ? webEngine.retry() : webEngine.download()
        }
    }
}
