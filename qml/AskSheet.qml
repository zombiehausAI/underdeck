import QtQuick

// Asks for one line of text.
Sheet {
    id: adding

    property bool wrong: false
    property string question: ""
    property string complaint: ""
    property string acceptLabel: "Add"
    required property var accept // takes the text; false when it will not do

    function add() {
        wrong = !accept(field.text);
        if (!wrong)
            close();
    }

    onVisibleChanged: {
        if (visible) {
            field.text = "";
            wrong = false;
            field.focusInput();
        }
    }

    Column {
        width: parent.width
        spacing: 14

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            text: adding.wrong ? adding.complaint : adding.question
            color: adding.wrong ? "#ffb020" : "#f4f4f6"
            font.pixelSize: 26 * look.textScale
        }

        Field {
            id: field

            width: parent.width
            theme: adding.theme
            label: "Tap here, then type or paste"
            onAccepted: adding.add()
        }

        Row {
            anchors.right: parent.right
            spacing: 12

            Choice {
                theme: adding.theme
                label: "Cancel"
                onTapped: adding.close()
            }

            Choice {
                theme: adding.theme
                label: adding.acceptLabel
                on: true
                onTapped: adding.add()
            }
        }
    }
}
