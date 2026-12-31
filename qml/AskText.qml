import QtQuick
import QtQuick.Window

// A small ordinary window on the main screen, for typing or pasting: the dashboard never takes
// the keyboard.
Window {
    id: adding

    required property Theme theme
    property bool wrong: false
    property string question: ""
    property string complaint: ""
    required property var accept // takes the text; false when it will not do

    function add() {
        wrong = !accept(field.text);
        if (!wrong)
            close();
    }

    title: "Underdeck"
    width: 640
    height: 260
    color: "#181a20"
    onVisibleChanged: {
        if (visible) {
            field.text = "";
            wrong = false;
            field.forceActiveFocus();
        }
    }

    Text {
        x: 24
        y: 24
        width: parent.width - 48
        wrapMode: Text.Wrap
        text: adding.wrong ? adding.complaint : adding.question
        color: "#f4f4f6"
        font.pixelSize: 18
    }

    Rectangle {
        x: 24
        y: 96
        width: parent.width - 48
        height: 48
        radius: 10
        color: "#2a2d37"
        clip: true

        TextInput {
            id: field

            anchors.fill: parent
            anchors.margins: 12
            color: "#f4f4f6"
            font.pixelSize: 16
            clip: true
            selectByMouse: true
            onAccepted: adding.add()
        }
    }

    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 24
        spacing: 12

        Choice {
            theme: adding.theme
            label: "Paste"
            onTapped: {
                field.selectAll();
                field.paste();
            }
        }

        Choice {
            theme: adding.theme
            label: "Cancel"
            onTapped: adding.close()
        }

        Choice {
            theme: adding.theme
            label: "Add"
            on: true
            onTapped: adding.add()
        }
    }
}
