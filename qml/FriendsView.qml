import QtQuick

// Everyone online on Steam.
Rectangle {
    id: view

    required property Theme theme

    visible: false
    color: "#0b0c12"
    // Only a real change counts: starting hidden must not cancel the tile's watching.
    property bool watching: false
    onVisibleChanged: {
        if (watching !== visible) {
            watching = visible;
            friends.watch(visible);
        }
    }

    MouseArea { anchors.fill: parent }

    Label {
        x: 24
        y: 40
        theme: view.theme
        text: "Friends on Steam"
        color: "#f4f4f6"
        opacity: 1
        font.pixelSize: 36 * look.textScale
    }

    Row {
        anchors.right: parent.right
        anchors.rightMargin: 24
        y: 24
        spacing: 12

        Choice {
            theme: view.theme
            label: "Forget my key"
            onTapped: {
                view.visible = false;
                friends.forget();
            }
        }

        Choice {
            theme: view.theme
            label: "Close"
            onTapped: view.visible = false
        }
    }

    Label {
        theme: view.theme
        anchors.centerIn: parent
        visible: friends.online.length === 0
        text: friends.status
        color: "#f4f4f6"
        font.pixelSize: 32 * look.textScale
    }

    ListView {
        anchors.fill: parent
        anchors.margins: 24
        anchors.topMargin: 120
        spacing: 10
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        model: friends.online

        delegate: Rectangle {
            id: card

            required property var modelData

            width: ListView.view.width
            height: 80
            radius: 18
            color: "#1b1d26"

            Text {
                anchors.fill: parent
                anchors.leftMargin: 24
                anchors.rightMargin: 24
                verticalAlignment: Text.AlignVCenter
                text: card.modelData.name + "  ·  " + (card.modelData.game || "Online")
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: card.modelData.game ? "#f4f4f6" : "#a9abb6"
                font.family: view.theme.font
                font.pixelSize: 30 * look.textScale
            }
        }
    }
}
