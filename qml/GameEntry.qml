import QtQuick

// One game in the launch list: its artwork, or else its name and, where it has one, its icon.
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

        Image {
            anchors.horizontalCenter: parent.horizontalCenter
            y: parent.height / 2 - height - 8
            width: 128
            height: 128
            visible: entry.modelData.icon !== undefined
            source: visible ? "image://icon/" + entry.modelData.icon : ""
            sourceSize: Qt.size(128, 128)
        }

        Text {
            anchors.fill: parent
            anchors.topMargin: entry.modelData.icon !== undefined ? parent.height / 2 : 16
            anchors.margins: 16
            visible: !entry.modelData.art
            text: entry.modelData.name
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            color: "white"
            font.pixelSize: 30 * look.textScale
        }

        MouseArea {
            id: tap

            anchors.fill: parent
            onClicked: entry.tapped()
        }
    }
}
