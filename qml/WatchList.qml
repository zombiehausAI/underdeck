import QtQuick

// Who the user follows that is live. A tap puts that channel on.
ListView {
    id: list

    required property Theme theme
    readonly property var watch: twitch.watch
    signal chosen()

    clip: true
    spacing: 10
    boundsBehavior: Flickable.StopAtBounds
    model: watch.following.length

    delegate: Rectangle {
        id: row

        required property int index
        readonly property var stream: list.watch.following[index] ?? ({})

        width: list.width
        height: 106
        radius: 16
        color: stream.login === list.watch.login ? "#3a3350" : tap.pressed ? "#2a2d37" : "#14161f"

        Image {
            id: picture

            x: 8
            y: 8
            width: 160
            height: 90
            source: row.stream.thumbnail ?? ""
            asynchronous: true
        }

        component Line: Text {
            anchors.left: picture.right
            anchors.leftMargin: 16
            anchors.right: parent.right
            anchors.rightMargin: 12
            textFormat: Text.PlainText // written by strangers
            elide: Text.ElideRight
            color: "#a9abb6"
            font.family: list.theme.font
            font.pixelSize: 20 * look.textScale
        }

        Line {
            y: 6
            text: (row.stream.name ?? "") + "  •  " + (row.stream.viewers ?? 0) + " watching"
            color: "#f4f4f6"
            font.pixelSize: 25 * look.textScale
            font.weight: Font.Bold
        }

        Line { y: 44; text: row.stream.title ?? "" }
        Line { y: 72; text: row.stream.category ?? "" }

        MouseArea {
            id: tap

            anchors.fill: parent
            onClicked: {
                list.watch.watch(row.stream.login);
                list.chosen();
            }
        }
    }
}
