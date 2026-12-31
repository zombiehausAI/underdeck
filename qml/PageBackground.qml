import QtQuick
import QtQuick.Layouts

ColumnLayout {
    id: page

    required property Theme theme
    property bool browsing: false

    spacing: 12

    FileBrowser {
        visible: page.browsing
        Layout.fillWidth: true
        Layout.fillHeight: true
        theme: page.theme
        onCancelled: page.browsing = false
        onPicked: (path, video) => {
            look.set("bg.picture", path);
            look.set("bg.kind", video ? "video" : "picture");
            page.browsing = false;
        }
    }

    Setting {
        visible: !page.browsing
        theme: page.theme
        title: "Background"

        Repeater {
            model: [["Plain", "plain"], ["Gradient", "gradient"], ["Cover art", "cover"]]

            Choice {
                required property var modelData

                theme: page.theme
                label: modelData[0]
                on: page.theme.backgroundKind === modelData[1]
                onTapped: look.set("bg.kind", modelData[1])
            }
        }

        Choice {
            theme: page.theme
            label: "My picture or video…"
            on: ["picture", "video"].includes(page.theme.backgroundKind)
            onTapped: page.browsing = true
        }
    }

    Setting {
        visible: !page.browsing
        theme: page.theme
        title: "Fit"

        Repeater {
            model: ["fill", "fit", "stretch", "tile"]

            Choice {
                required property string modelData

                theme: page.theme
                label: modelData[0].toUpperCase() + modelData.slice(1)
                on: (look.values["bg.fit"] ?? "fill") === modelData
                onTapped: look.set("bg.fit", modelData)
            }
        }
    }

    Range { visible: !page.browsing; theme: page.theme; title: "Darken"; key: "bg.dim" }
    Range { visible: !page.browsing; theme: page.theme; title: "Blur picture"; key: "bg.blur" }

    Item {
        visible: !page.browsing
        Layout.fillHeight: true
    }
}
