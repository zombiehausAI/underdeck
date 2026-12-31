import QtQuick
import QtQuick.Layouts

// Saving, loading and resetting whole looks.
ColumnLayout {
    id: page

    required property Theme theme
    property var files: []
    property string note: ""

    spacing: 12
    Component.onCompleted: files = look.saved()

    Setting {
        theme: page.theme
        title: "This look"

        Choice {
            theme: page.theme
            label: "Save a copy"
            onTapped: {
                const path = look.saveCopy();
                page.note = path ? "Saved to " + path : "Could not save.";
                page.files = look.saved();
            }
        }

        Choice {
            theme: page.theme
            label: "Reset everything"
            onTapped: {
                look.reset();
                page.note = "Back to the Aurora style.";
            }
        }
    }

    Label {
        theme: page.theme
        Layout.fillWidth: true
        text: page.note || "Saved looks are files you can give to friends. Put theirs in the same folder."
        elide: Text.ElideMiddle
        color: "#a9abb6"
        opacity: 1
        font.pixelSize: 24 * look.textScale
    }

    ListView {
        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        spacing: 8
        boundsBehavior: Flickable.StopAtBounds
        model: page.files

        delegate: Choice {
            required property string modelData

            theme: page.theme
            width: ListView.view.width
            label: modelData.split("/").pop().replace(".underdeck.json", "")
            onTapped: page.note = look.load(modelData) ? "Loaded." : "That file is not a look."
        }
    }
}
