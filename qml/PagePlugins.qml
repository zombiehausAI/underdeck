import QtQuick
import QtQuick.Layouts

// Plugins: adding and checking for updates at the top, then one row for each.
ColumnLayout {
    id: page

    required property Theme theme
    property string picking: "" // the plugin whose widgets are listed

    spacing: 10

    // A tall screen has no room for the result beside the buttons.
    readonly property bool narrow: width < 900 * look.textScale

    RowLayout {
        Layout.fillWidth: true
        spacing: 12

        Choice {
            theme: page.theme
            label: "Add from GitHub…"
            onTapped: add.openFor("")
        }

        // Ours, one tap away until it is installed.
        Choice {
            visible: plugins.all.length >= 0 && !plugins.find("starcitizen")
            theme: page.theme
            label: "Get the Star Citizen screen"
            onTapped: add.openFor("zombiehausAI/underdeck-starcitizen")
        }

        Label {
            theme: page.theme
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignRight
            text: page.narrow ? "" : pluginChecker.status
            elide: Text.ElideRight
            color: "#a9abb6"
            opacity: 1
            font.pixelSize: 22 * look.textScale
        }

        Choice {
            theme: page.theme
            label: "Check for updates"
            enabled: !pluginChecker.busy
            onTapped: pluginChecker.check()
        }
    }

    Label {
        theme: page.theme
        Layout.fillWidth: true
        text: plugins.safeMode ? "The last start failed, so all plugins were turned off."
            : page.narrow && pluginChecker.status ? pluginChecker.status
            : plugins.all.length ? "Plugins run with your full rights. Only turn on ones you trust."
            : "No plugins yet. Add one from GitHub, or put its folder in " + plugins.folder
        wrapMode: Text.WrapAnywhere
        color: "#a9abb6"
        opacity: 1
        font.pixelSize: 22 * look.textScale
    }

    Flickable {
        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        contentHeight: rows.height
        boundsBehavior: Flickable.StopAtBounds

        Column {
            id: rows

            width: parent.width
            spacing: 6

            Repeater {
                model: plugins.all

                PluginRow {
                    required property var modelData

                    width: rows.width
                    theme: page.theme
                    plugin: modelData
                    picking: page.picking === modelData.id
                    onPickWidgets: page.picking = picking ? "" : modelData.id
                    onUpdate: add.openFor(modelData.source)
                }
            }
        }
    }

    // In an Item of its own: the sheet lays itself out, which a layout would not allow.
    Item {
        Layout.preferredHeight: 0

        PluginInstall {
            id: add

            theme: page.theme
        }
    }
}
