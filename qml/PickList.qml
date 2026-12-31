import QtQuick

// A list to pick one thing from: output devices, OBS scenes. A tap outside closes it.
Item {
    id: picker

    required property Theme theme
    property var model
    signal picked(string name)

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
            model: picker.model

            delegate: Rectangle {
                id: row

                required property var modelData

                width: list.width
                height: 96
                radius: 24
                color: modelData.current ? "#f4f4f6" : "#2a2d37"
                opacity: tap.pressed ? 0.7 : 1

                Text {
                    anchors.fill: parent
                    anchors.leftMargin: 32
                    anchors.rightMargin: 32
                    verticalAlignment: Text.AlignVCenter
                    text: row.modelData.label
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    color: row.modelData.current ? "#14130f" : "#f4f4f6"
                    font.family: picker.theme.font
                    font.pixelSize: 34 * look.textScale
                }

                MouseArea {
                    id: tap

                    anchors.fill: parent
                    onClicked: {
                        picker.picked(row.modelData.name);
                        picker.visible = false;
                    }
                }
            }
        }
    }
}
