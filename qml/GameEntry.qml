import QtQuick

// One game in the launch list: its artwork, or its name without any.
Item {
    id: entry

    required property var modelData
    signal tapped()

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
            onClicked: entry.tapped()
        }
    }
}
