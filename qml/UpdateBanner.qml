import QtQuick

// A newer version: shown until it is accepted or put off. Nothing downloads before that.
Rectangle {
    id: banner

    required property Theme theme
    property bool reading: false // showing what changed

    visible: updater.available !== ""
    width: column.width + 48
    height: column.height + 20
    radius: 40
    color: "#181a20"
    border.width: 2
    border.color: "#4a6fd6"

    Column {
        id: column

        anchors.centerIn: parent
        spacing: 12

        // Text from the internet, so it is never read as markup.
        Label {
            theme: banner.theme
            visible: banner.reading
            width: Math.max(row.width, 520)
            topPadding: 12
            text: updater.notes || "No notes came with this version."
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            maximumLineCount: 12
            elide: Text.ElideRight
            color: "#f4f4f6"
            opacity: 1
            font.pixelSize: 24 * look.textScale
        }

        // Kept narrow enough to stay over the cover art: title above, buttons below.
        Label {
            theme: banner.theme
            width: Math.max(row.width, 520)
            topPadding: 8
            text: updater.busy || !updater.status.startsWith("Version") ? updater.status
                : "Underdeck " + updater.available + " is available"
            wrapMode: Text.Wrap
            color: "#f4f4f6"
            opacity: 1
            font.pixelSize: 26 * look.textScale
        }

        Row {
            id: row

            spacing: 16

            Choice {
                theme: banner.theme
                visible: !updater.busy
                label: "What's new"
                on: banner.reading
                onTapped: banner.reading = !banner.reading
            }

            Choice {
                theme: banner.theme
                visible: updater.canInstall && !updater.busy
                label: "Update"
                color: "#4a6fd6"
                onTapped: updater.install()
            }

            Choice {
                theme: banner.theme
                visible: !updater.busy
                label: "Later"
                onTapped: updater.later()
            }
        }
    }
}
