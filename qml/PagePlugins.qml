import QtQuick
import QtQuick.Layouts

// Turning plugins on and off. Turning one on asks first.
ColumnLayout {
    id: page

    required property Theme theme
    property var asking: null

    spacing: 12

    Label {
        theme: page.theme
        Layout.fillWidth: true
        text: plugins.safeMode ? "The last start failed, so all plugins were turned off."
            : plugins.all.length ? "Plugins run with your full rights. Only turn on ones you trust."
            : "No plugins yet. Put their folders in " + plugins.folder
        wrapMode: Text.WrapAnywhere
        color: "#a9abb6"
        opacity: 1
        font.pixelSize: 24
    }

    Setting {
        visible: page.asking !== null
        theme: page.theme

        Label {
            theme: page.theme
            Layout.fillWidth: true
            text: page.asking ? "“" + page.asking.name + "” can do anything you can do on this computer." : ""
            wrapMode: Text.WordWrap
            color: "#ffb020"
            opacity: 1
            font.pixelSize: 26
        }

        Choice {
            theme: page.theme
            label: "Turn on"
            onTapped: {
                plugins.setEnabled(page.asking.id, true);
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
