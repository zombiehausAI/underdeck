import QtQuick

// One application in the launch list; favourites, or games while marking, have a border.
Item {
    id: entry

    required property var modelData
    property bool marked: modelData.favourite
    signal tapped()

    Rectangle {
        anchors.fill: parent
        anchors.margins: 10
        radius: 20
        color: "#2a2d37"
        border.width: entry.marked ? 3 : 0
        border.color: "#4a6fd6"
        scale: tap.pressed ? 0.96 : 1

        Column {
            anchors.centerIn: parent
            width: parent.width - 24
            spacing: 14

            Image {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 112
                height: 112
                source: "image://icon/" + entry.modelData.icon
                sourceSize: Qt.size(112, 112)
            }

            Text {
                width: parent.width
                text: entry.modelData.name
                textFormat: Text.PlainText
                wrapMode: Text.WordWrap
                maximumLineCount: 2
                elide: Text.ElideRight
                horizontalAlignment: Text.AlignHCenter
                color: "#f4f4f6"
                font.pixelSize: 24 * look.textScale
            }
        }

        MouseArea {
            id: tap

            anchors.fill: parent
            onClicked: entry.tapped()
        }
    }
}
