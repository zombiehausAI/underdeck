import QtQuick
import QtQuick.Controls.Basic

// First run, in an ordinary window so a mouse can use it before touch works.
Rectangle {
    id: welcome

    color: "#181a20"

    component Choice: Button {
        id: control

        property bool on: false

        height: 56
        leftPadding: 24
        rightPadding: 24
        contentItem: Text {
            text: control.text
            textFormat: Text.PlainText
            color: control.on ? "#14130f" : "#f4f4f6"
            font.pixelSize: 18
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
        background: Rectangle {
            radius: 12
            color: control.on ? "#f4f4f6" : control.hovered ? "#3a3e4c" : "#2a2d37"
        }
    }

    Column {
        anchors.fill: parent
        anchors.margins: 32
        spacing: 14

        Text {
            text: "Which screen should Underdeck use?"
            color: "white"
            font.pixelSize: 26
        }

        Repeater {
            model: setup.screens

            Choice {
                required property var modelData

                width: parent.width
                text: modelData.label
                on: modelData.chosen
                onClicked: setup.choose(modelData.connector)
            }
        }

        Text {
            visible: setup.needsTouch
            width: parent.width
            wrapMode: Text.WordWrap
            text: "The Edge's touchscreen is not yet matched to the Edge, so taps would land on another screen."
            color: "#ffb020"
            font.pixelSize: 18
        }

        Row {
            visible: setup.needsTouch
            spacing: 12

            Choice {
                text: "Set up touch"
                on: true
                onClicked: setup.setUpTouch()
            }

            Choice {
                text: "Not now"
                onClicked: setup.declineTouch()
            }
        }
    }
}
