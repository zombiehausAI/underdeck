import QtQuick
import QtQuick.Layouts

// A titled column of touch rows: scenes, or the sources of one.
ColumnLayout {
    id: column

    required property Theme theme
    property string title: ""
    property var model // each: label, value, on, live, was
    signal picked(var value, var was)

    spacing: 12

    Label {
        Layout.fillWidth: true
        theme: column.theme
        text: column.title
        color: "#a9abb6"
        opacity: 1
        font.pixelSize: 22 * look.textScale
        elide: Text.ElideRight
    }

    ListView {
        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        spacing: 8
        boundsBehavior: Flickable.StopAtBounds
        model: column.model

        delegate: Rectangle {
            id: row

            required property var modelData

            width: ListView.view.width
            height: 76
            radius: 18
            color: modelData.on ? "#f4f4f6" : "#2a2d37"
            opacity: tap.pressed ? 0.7 : 1
            border.width: modelData.live ? 4 : 0
            border.color: "#d9483f"

            Text {
                anchors.fill: parent
                anchors.leftMargin: 20
                anchors.rightMargin: 20
                verticalAlignment: Text.AlignVCenter
                text: row.modelData.label
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: row.modelData.on ? "#14130f" : "#f4f4f6"
                font.family: column.theme.font
                font.pixelSize: 28 * look.textScale
            }

            MouseArea {
                id: tap

                anchors.fill: parent
                onClicked: column.picked(row.modelData.value, row.modelData.was)
            }
        }
    }
}
