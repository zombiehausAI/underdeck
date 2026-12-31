import QtQuick

// One line to type or paste into.
Row {
    id: field

    required property Theme theme
    property string label: ""
    property bool secret: false
    property alias text: input.text
    signal accepted()

    function focusInput() {
        input.forceActiveFocus();
    }

    spacing: 12

    Rectangle {
        width: field.width - paste.width - field.spacing
        height: 72
        radius: 14
        color: "#2a2d37"
        border.width: input.activeFocus ? 2 : 0
        border.color: "#7d9ef0"
        clip: true

        Text {
            anchors.fill: input
            visible: input.text === ""
            textFormat: Text.PlainText
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
            text: field.label
            color: "#777a85"
            font.pixelSize: 26 * look.textScale
        }

        TextInput {
            id: input

            anchors.fill: parent
            anchors.leftMargin: 20
            anchors.rightMargin: 20
            verticalAlignment: TextInput.AlignVCenter
            color: "#f4f4f6"
            font.pixelSize: 26 * look.textScale
            clip: true
            selectByMouse: true
            echoMode: field.secret ? TextInput.Password : TextInput.Normal
            onAccepted: field.accepted()
        }
    }

    Choice {
        id: paste

        theme: field.theme
        label: "Paste"
        onTapped: {
            input.forceActiveFocus();
            input.selectAll();
            input.paste();
        }
    }
}
