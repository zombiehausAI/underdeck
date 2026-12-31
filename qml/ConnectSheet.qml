import QtQuick

// Asks for what a service needs before it will talk.
Sheet {
    id: asking

    property string question: ""
    property string complaint: ""
    property var fields: [] // label, secret
    required property var accept // takes the values; returns what is wrong, or nothing

    function done() {
        const values = [];
        for (let i = 0; i < rows.count; i++)
            values.push(rows.itemAt(i).text);
        complaint = accept(values);
        if (!complaint)
            close();
    }

    onVisibleChanged: {
        complaint = "";
        for (let i = 0; i < rows.count; i++)
            rows.itemAt(i).text = ""; // keys do not linger in a closed panel
    }

    Column {
        width: parent.width
        spacing: 20

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            text: asking.complaint || asking.question
            color: asking.complaint ? "#ffb020" : "#f4f4f6"
            font.pixelSize: 26 * look.textScale
        }

        Repeater {
            id: rows

            model: asking.fields

            Field {
                required property var modelData

                width: parent.width
                theme: asking.theme
                label: modelData.label
                secret: modelData.secret
                onAccepted: asking.done()
            }
        }

        Row {
            anchors.right: parent.right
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
}
