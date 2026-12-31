import QtQuick

// Recently played Steam games; tap one to start it.
Rectangle {
    id: list

    required property Theme theme

    visible: false
    color: "#f20b0c12"

    MouseArea { anchors.fill: parent }

    Choice {
        id: close

        theme: list.theme
        label: "Close"
        anchors.right: parent.right
        anchors.margins: list.theme.gap
        y: 24
        onTapped: list.visible = false
    }

    Label {
        theme: list.theme
        x: list.theme.gap
        anchors.verticalCenter: close.verticalCenter
        text: games.recent.length ? "Recently played" : "No Steam games were found on this computer."
        color: "#f4f4f6"
        opacity: 1
        font.pixelSize: 36
    }

    GridView {
        anchors.fill: parent
        anchors.margins: list.theme.gap
        anchors.topMargin: 120
        clip: true
        cellWidth: Math.floor(width / Math.max(1, Math.floor(width / 280)))
        cellHeight: Math.min(height, 440)
        boundsBehavior: Flickable.StopAtBounds
        model: games.recent

        delegate: Item {
            id: entry

            required property var modelData

            width: GridView.view.cellWidth
            height: GridView.view.cellHeight

            Rectangle {
                anchors.fill: parent
                anchors.margins: 10
                radius: 20
                color: "#2a2d37"
                clip: true
                scale: tap.pressed ? 0.96 : 1

                Image {
                    anchors.fill: parent
                    source: entry.modelData.art ? "file://" + encodeURI(entry.modelData.art) : ""
                    sourceSize.width: 320
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                }

                Text {
                    anchors.fill: parent
                    anchors.margins: 16
                    visible: !entry.modelData.art
                    text: entry.modelData.name
                    textFormat: Text.PlainText
                    wrapMode: Text.WordWrap
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    color: "white"
                    font.pixelSize: 30
                }

                MouseArea {
                    id: tap

                    anchors.fill: parent
                    onClicked: {
                        games.launch(entry.modelData.id);
                        list.visible = false;
                    }
                }
            }
        }
    }
}
