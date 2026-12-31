import QtQuick
import QtQuick.Window

// An ordinary window on the main screen for pasting addresses and keys.
Window {
    id: asking

    required property Theme theme
    property string question: ""
    property string complaint: ""
    property var fields: [] // label, secret
    required property var accept // takes the values; returns what is wrong, or nothing

    function done() {
        const values = [];
        for (let i = 0; i < rows.count; i++)
            values.push(rows.itemAt(i).value);
        complaint = accept(values);
        if (!complaint)
            close();
    }

    title: "Underdeck"
    width: 640
    height: 180 + fields.length * 64
    color: "#181a20"
    onVisibleChanged: {
        complaint = "";
        for (let i = 0; i < rows.count; i++)
            rows.itemAt(i).clear(); // keys do not linger in a closed window
    }

    Text {
        x: 24
        y: 20
        width: parent.width - 48
        wrapMode: Text.Wrap
        text: asking.complaint || asking.question
        color: "#f4f4f6"
        font.pixelSize: 16
    }

    Column {
        x: 24
        y: 80
        width: parent.width - 48
        spacing: 16

        Repeater {
            id: rows

            model: asking.fields

            Row {
                id: row

                required property var modelData
                readonly property string value: field.text

                function clear() {
                    field.text = "";
                }

                width: parent.width
                spacing: 12

                Rectangle {
                    width: parent.width - paste.width - parent.spacing
                    height: 48
                    radius: 10
                    color: "#2a2d37"
                    clip: true

                    Text {
                        anchors.fill: field
                        visible: field.text === ""
                        text: row.modelData.label
                        color: "#777a85"
                        font.pixelSize: 16
                    }

                    TextInput {
                        id: field

                        anchors.fill: parent
                        anchors.margins: 12
                        color: "#f4f4f6"
                        font.pixelSize: 16
                        clip: true
                        selectByMouse: true
                        echoMode: row.modelData.secret ? TextInput.Password : TextInput.Normal
                        onAccepted: asking.done()
                    }
                }

                Choice {
                    id: paste

                    theme: asking.theme
                    implicitHeight: 48
                    label: "Paste"
                    onTapped: {
                        field.selectAll();
                        field.paste();
                    }
                }
            }
        }
    }

    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 24
        spacing: 12

        Choice {
            theme: asking.theme
            label: "Cancel"
            onTapped: asking.close()
        }

        Choice {
            theme: asking.theme
            label: "Connect"
            on: true
            onTapped: asking.done()
        }
    }
}
