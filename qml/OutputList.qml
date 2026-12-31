import QtQuick

// Every output device, to pick one from. A tap outside the list closes it.
Item {
    id: picker

    required property Theme theme

    visible: false

    Rectangle {
        anchors.fill: parent
        color: "#b0000000"
    }

    MouseArea {
        anchors.fill: parent
        onClicked: picker.visible = false
    }

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(1100, parent.width - 2 * picker.theme.gap)
        height: Math.min(list.contentHeight + 48, parent.height - 2 * picker.theme.gap)
        radius: picker.theme.corner
        color: "#1b1d26"

        // Keeps taps between the rows from closing the list.
        MouseArea { anchors.fill: parent }

        ListView {
            id: list

            anchors.fill: parent
            anchors.margins: 24
            spacing: 12
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: volume.outputs

            delegate: Rectangle {
                id: row

                required property var modelData

                width: list.width
                height: 96
                radius: 24
                color: modelData.current ? picker.theme.accent : picker.theme.chip
                opacity: tap.pressed ? 0.7 : 1

                Text {
                    anchors.fill: parent
                    anchors.leftMargin: 32
                    anchors.rightMargin: 32
                    verticalAlignment: Text.AlignVCenter
                    text: row.modelData.label
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    color: row.modelData.current ? picker.theme.accentInk : picker.theme.ink
                    font.family: picker.theme.font
                    font.pixelSize: 34
                }

                MouseArea {
                    id: tap

                    anchors.fill: parent
                    onClicked: {
                        volume.setOutput(row.modelData.name);
                        picker.visible = false;
                    }
                }
            }
        }
    }
}
