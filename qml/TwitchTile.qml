import QtQuick

// Whether the channel is live and how many are watching, with a button to clip.
Rectangle {
    id: tile

    required property Theme theme
    signal open()

    radius: theme.corner * 0.75
    color: theme.card
    clip: true

    TwitchClip { id: clipper }

    MouseArea {
        anchors.fill: parent
        onClicked: tile.open()
    }

    Rectangle {
        id: dot

        x: 20
        anchors.verticalCenter: parent.verticalCenter
        visible: twitch.state === "in"
        width: 18
        height: 18
        radius: 9
        color: twitch.live ? tile.theme.danger : tile.theme.rail
    }

    Label {
        theme: tile.theme
        anchors.left: dot.visible ? dot.right : parent.left
        anchors.leftMargin: 16
        anchors.right: button.visible ? button.left : parent.right
        anchors.rightMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        text: twitch.state !== "in" ? "Sign in to Twitch"
            : twitch.note ? twitch.note
            : twitch.live ? twitch.viewers + " watching" : "Offline"
        font.pixelSize: 24 * look.textScale
    }

    Rectangle {
        id: button

        anchors.right: parent.right
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        visible: clipper.possible && tile.width > 280
        width: Math.min(180, tile.width * 0.4)
        height: Math.min(80, tile.height - 16)
        radius: tile.theme.corner * 0.6
        color: tile.theme.chip
        scale: press.pressed ? 0.93 : 1

        Label {
            theme: tile.theme
            anchors.centerIn: parent
            text: "Clip that"
            font.pixelSize: 22 * look.textScale
        }

        MouseArea {
            id: press

            anchors.fill: parent
            onClicked: clipper.take()
        }
    }
}
