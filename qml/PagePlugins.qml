import QtQuick
import QtQuick.Layouts
import "layouts.js" as Layouts

// Turning plugins on and off. Turning one on asks first.
ColumnLayout {
    id: page

    required property Theme theme
    property var asking: null
    property string picking: "" // the plugin whose widgets are listed

    spacing: 12

    Label {
        theme: page.theme
        Layout.fillWidth: true
        text: plugins.safeMode ? "The last start failed, so all plugins were turned off."
            : plugins.all.length ? "Plugins run with your full rights. Only turn on ones you trust."
            : "No plugins yet. Add one from GitHub, or put its folder in " + plugins.folder
        wrapMode: Text.WrapAnywhere
        color: "#a9abb6"
        opacity: 1
        font.pixelSize: 24 * look.textScale
    }

    Setting {
        visible: page.asking !== null
        theme: page.theme

        Label {
            theme: page.theme
            Layout.fillWidth: true
            text: page.asking ? "“" + page.asking.name + "” can do anything you can do on this computer."
                + (page.asking.needsPackages ? " The Python packages it asks for are downloaded too." : "") : ""
            wrapMode: Text.WordWrap
            color: "#ffb020"
            opacity: 1
            font.pixelSize: 26 * look.textScale
        }

        Choice {
            theme: page.theme
            label: "Turn on"
            onTapped: {
                plugins.setEnabled(page.asking.id, true);
                page.asking.installPackages(); // does nothing when it needs none
                page.asking = null;
            }
        }

        Choice {
            theme: page.theme
            label: "Cancel"
            onTapped: page.asking = null
        }
    }

    Repeater {
        model: plugins.all

        Choice {
            required property var modelData

            visible: modelData.enabled && modelData.needsPackages
            theme: page.theme
            label: modelData.installing ? "Installing packages for " + modelData.name + "…"
                : "Download and install the packages " + modelData.name + " asks for"
            enabled: !modelData.installing
            onTapped: modelData.installPackages()
        }
    }

    Flow {
        Layout.fillWidth: true
        spacing: 8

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

        Repeater {
            model: plugins.all

            Choice {
                required property var modelData

                visible: modelData.source !== ""
                theme: page.theme
                label: "Check " + modelData.name + " for updates"
                onTapped: add.openFor(modelData.source)
            }
        }

        Repeater {
            model: plugins.all

            Choice {
                required property var modelData

                visible: modelData.enabled && modelData.fields.length > 0
                theme: page.theme
                label: modelData.name + " settings"
                onTapped: pluginScreen.ask("settings:" + modelData.id)
            }
        }
    }

    // For each plugin with a screen of its own: whether it takes over, and what goes on it.
    Repeater {
        model: pluginScreen.offered

        ColumnLayout {
            id: screen

            required property var modelData

            Layout.fillWidth: true
            spacing: 8

            Flow {
                Layout.fillWidth: true
                spacing: 8

                Choice {
                    theme: page.theme
                    label: screen.modelData.name + " takes the screen when its game starts"
                        + (screen.modelData.takeover ? " · on" : " · off")
                    on: screen.modelData.takeover
                    onTapped: plugins.setTakeover(screen.modelData.id, !screen.modelData.takeover)
                }

                // One list at a time, so several such plugins still fit on the Edge.
                Choice {
                    theme: page.theme
                    label: "Widgets on it · " + screen.modelData.widgets.length
                    on: page.picking === screen.modelData.id
                    onTapped: page.picking = page.picking === screen.modelData.id ? "" : screen.modelData.id
                }
            }

            Label {
                visible: page.picking === screen.modelData.id
                theme: page.theme
                Layout.fillWidth: true
                text: "Widgets on its screen. " + screen.modelData.name + " decides where they go."
                color: "#a9abb6"
                opacity: 1
                font.pixelSize: 22 * look.textScale
            }

            Flow {
                visible: page.picking === screen.modelData.id
                Layout.fillWidth: true
                spacing: 8

                Repeater {
                    model: ["media", "clock"].concat(monitor.ids, "obs", "actions", "notifications",
                        "batteries", "game", Layouts.optional,
                        plugins.active.map(id => "plugin-" + id))

                    Choice {
                        required property string modelData

                        theme: page.theme
                        label: Layouts.tileName(modelData, monitor.readings)
                        on: screen.modelData.widgets.indexOf(modelData) >= 0
                        onTapped: plugins.toggleWidget(screen.modelData.id, modelData)
                    }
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

    ListView {
        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        spacing: 8
        boundsBehavior: Flickable.StopAtBounds
        model: plugins.all

        delegate: Choice {
            required property var modelData

            theme: page.theme
            width: ListView.view.width
            label: modelData.name + (modelData.enabled ? " · on" : " · off")
                + (modelData.error ? " · " + modelData.error : "")
            on: modelData.enabled
            onTapped: {
                if (modelData.enabled)
                    plugins.setEnabled(modelData.id, false);
                else
                    page.asking = modelData;
            }
        }
    }
}
