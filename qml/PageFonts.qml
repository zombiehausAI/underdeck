import QtQuick
import QtQuick.Layouts

// Every font on the system.
ColumnLayout {
    id: page

    required property Theme theme

    spacing: 12

    ListView {
        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        spacing: 8
        boundsBehavior: Flickable.StopAtBounds
        model: Qt.fontFamilies()

        delegate: Rectangle {
            id: row

            required property string modelData
            readonly property bool on: page.theme.font === modelData

            width: ListView.view.width
            height: 76
            radius: 16
            color: on ? "#f4f4f6" : "#2a2d37"

            Text {
                x: 24
                width: parent.width - 48
                anchors.verticalCenter: parent.verticalCenter
                text: row.modelData
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: row.on ? "#14130f" : "#f4f4f6"
                font.family: row.modelData
                font.pixelSize: 32
            }

            MouseArea {
                anchors.fill: parent
                onClicked: look.set("font", row.modelData)
            }
        }
    }
}
