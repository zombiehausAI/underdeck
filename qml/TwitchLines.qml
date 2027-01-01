import QtQuick

// Chat, newest at the foot. It follows along until scrolled back. A tap on a line acts on it.
Rectangle {
    id: chat

    required property Theme theme
    property bool follow: true
    property var model: twitch.chat
    signal picked(string messageId, string userId, string name, string words)

    radius: 18
    color: "#14161f"
    clip: true

    function latest() {
        follow = true;
        list.positionViewAtEnd();
    }

    Label {
        theme: chat.theme
        anchors.centerIn: parent
        visible: list.count === 0
        text: "Nothing has been said yet"
        color: "#777a85"
        opacity: 1
        font.pixelSize: 26 * look.textScale
    }

    ListView {
        id: list

        anchors.fill: parent
        anchors.margins: 14
        spacing: 4
        boundsBehavior: Flickable.StopAtBounds
        model: chat.model
        onCountChanged: {
            if (chat.follow)
                Qt.callLater(list.positionViewAtEnd);
        }
        onMovementEnded: chat.follow = atYEnd

        delegate: Item {
            id: line

            required property string messageId
            required property string userId
            required property string name
            required property string colour
            required property string words
            required property string rich
            required property var badges

            width: list.width
            height: Math.max(52, said.implicitHeight + 14)

            Rectangle {
                anchors.fill: parent
                radius: 10
                color: "#2a2d37"
                visible: tap.pressed
            }

            Row {
                id: worn

                x: 8
                anchors.verticalCenter: parent.verticalCenter
                spacing: 4

                Repeater {
                    model: line.badges

                    Image {
                        required property string modelData

                        width: 28
                        height: 28
                        source: modelData
                    }
                }
            }

            Text {
                id: who

                anchors.left: worn.right
                anchors.leftMargin: line.badges.length ? 8 : 0
                anchors.verticalCenter: parent.verticalCenter
                width: Math.min(implicitWidth, line.width * 0.3)
                text: line.name
                textFormat: Text.PlainText // chat is written by strangers
                elide: Text.ElideRight
                // Twitch lets people pick colours too dark to read here.
                color: line.colour === "" ? "#b9a3ff"
                    : chat.theme.readableOn(line.colour) === "#f7f6f2" ? Qt.lighter(line.colour, 1.9) : line.colour
                font.family: chat.theme.font
                font.pixelSize: 24 * look.textScale
                font.weight: Font.Bold
            }

            Text {
                id: said

                anchors.left: who.right
                anchors.leftMargin: 14
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                text: line.rich // escaped; only Twitch's own pictures are added
                textFormat: Text.StyledText
                wrapMode: Text.Wrap
                color: "#f4f4f6"
                font.family: chat.theme.font
                font.pixelSize: 24 * look.textScale
            }

            MouseArea {
                id: tap

                anchors.fill: parent
                onClicked: chat.picked(line.messageId, line.userId, line.name, line.words)
            }
        }
    }

    Choice {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 10
        theme: chat.theme
        visible: !chat.follow
        label: "Latest ↓"
        onTapped: chat.latest()
    }
}
