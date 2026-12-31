import QtQuick
import QtQuick.Layouts

// How large text is, and every font on the system.
ColumnLayout {
    id: page

    required property Theme theme

    spacing: 12

    Setting {
        theme: page.theme
        title: "Text size"

        Repeater {
            model: [0.85, 1, 1.15, 1.3, 1.45]

            Choice {
                required property real modelData

                theme: page.theme
                label: Math.round(modelData * 100) + " %"
                on: Math.abs(look.textScale - modelData) < 0.01
                onTapped: look.set("font.scale", modelData)
            }
        }
    }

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
                font.pixelSize: 32 * look.textScale
            }

            MouseArea {
                anchors.fill: parent
                onClicked: look.set("font", row.modelData)
            }
        }
    }
}
