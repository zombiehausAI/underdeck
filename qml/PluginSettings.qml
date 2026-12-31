import QtQuick

// A plugin's own settings, as its manifest lists them.
Sheet {
    id: panel

    property var plugin: null
    readonly property var fields: plugin ? plugin.fields : []

    // Saved, with every secret now held: there is nothing left to set up.
    signal finished()

    function openFor(id) {
        plugin = plugins.find(id);
        if (!plugin || !plugin.fields.length)
            return;
        for (let i = 0; i < rows.count; i++)
            rows.itemAt(i).reset();
        show();
    }

    // All at once, so the helper hears of one change. An empty secret keeps the saved one.
    function save() {
        const values = {};
        for (let i = 0; i < rows.count; i++) {
            const row = rows.itemAt(i);
            if (!row.secret || row.text.trim() !== "")
                values[row.key] = row.text.trim();
        }
        plugin.saveAll(values);
        close();
        if (plugin.fields.every(field => !field.secret || (plugin.settings[field.key] ?? "") !== ""))
            finished();
    }

    title: plugin ? plugin.name + " settings" : ""

    Column {
        width: parent.width
        spacing: 16

        Text {
            width: parent.width
            visible: text !== ""
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            text: panel.plugin?.values.status?.text ?? ""
            color: "#ffb020"
            font.pixelSize: 24 * look.textScale
        }

        Repeater {
            id: rows

            model: panel.fields

            Field {
                required property var modelData
                readonly property string key: modelData.key
                readonly property bool saved: (panel.plugin?.settings[modelData.key] ?? "") !== ""

                function reset() {
                    text = secret ? "" : panel.plugin.settings[key] ?? "";
                }

                width: parent.width
                theme: panel.theme
                secret: modelData.secret
                label: modelData.label + (secret && saved ? " (saved: leave empty to keep it)"
                    : modelData.hint ? " (" + modelData.hint + ")" : "")
                onAccepted: panel.save()
                Component.onCompleted: reset()
            }
        }

        Row {
            anchors.right: parent.right
            spacing: 12

            Choice {
                theme: panel.theme
                label: "Cancel"
                onTapped: panel.close()
            }

            Choice {
                theme: panel.theme
                label: "Save"
                on: true
                onTapped: panel.save()
            }
        }
    }
}
