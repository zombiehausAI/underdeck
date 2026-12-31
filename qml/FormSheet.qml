import QtQuick

// A few lines to fill in, and one of a few choices.
Sheet {
    id: form

    property var labels: []
    property var choices: [] // each: label, value
    property var chosen: null
    property string accept: "Start"
    property var done: null // takes the lines and the choice; false when they will not do
    property bool wrong: false

    function open(heading, fields, options, word, then, first) {
        title = heading;
        labels = fields;
        choices = options;
        chosen = options.length ? options[0].value : null;
        accept = word;
        done = then;
        wrong = false;
        show();
        lines.itemAt(0).text = first ?? "";
        lines.itemAt(0).focusInput();
    }

    function send() {
        const values = [];
        for (let i = 0; i < lines.count; i++)
            values.push(lines.itemAt(i).text.trim());
        wrong = !done(values, chosen);
        if (!wrong)
            close();
    }

    Column {
        width: parent.width
        spacing: 14

        Repeater {
            id: lines

            model: form.labels

            Field {
                required property string modelData

                width: parent.width
                theme: form.theme
                label: modelData
                onAccepted: form.send()
            }
        }

        Text {
            visible: form.wrong
            text: "Fill in more of these first."
            color: "#ffb020"
            font.pixelSize: 24 * look.textScale
        }

        Flow {
            width: parent.width
            spacing: 12

            Repeater {
                model: form.choices

                Choice {
                    required property var modelData

                    theme: form.theme
                    label: modelData.label
                    on: form.chosen === modelData.value
                    onTapped: form.chosen = modelData.value
                }
            }
        }

        Row {
            anchors.right: parent.right
            spacing: 12

            Choice {
                theme: form.theme
                label: "Cancel"
                onTapped: form.close()
            }

            Choice {
                theme: form.theme
                label: form.accept
                on: true
                onTapped: form.send()
            }
        }
    }
}
