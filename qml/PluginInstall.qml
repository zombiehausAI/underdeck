import QtQuick

// Adding a plugin from a GitHub release: what was found is shown before anything is fetched.
Sheet {
    id: panel

    property string wanted: ""
    readonly property var offer: installer.offer
    readonly property bool found: offer.repo !== undefined
    // The one already installed from this repository, if there is one.
    readonly property var had: found ? plugins.all.find(plugin =>
        plugin.source.toLowerCase() === offer.repo.toLowerCase()) ?? null : null

    function openFor(repo) {
        wanted = repo;
        installer.clear();
        address.text = repo;
        if (repo !== "")
            installer.look(repo);
        show();
    }

    title: "Add a plugin from GitHub"

    Column {
        width: parent.width
        spacing: 16

        Field {
            id: address

            visible: panel.wanted === ""
            width: parent.width
            theme: panel.theme
            label: "owner/name, or the address of its GitHub page"
            onAccepted: installer.look(text)
        }

        Text {
            width: parent.width
            visible: text !== ""
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            text: installer.status
            color: "#f4f4f6"
            font.pixelSize: 26 * look.textScale
        }

        Text {
            width: parent.width
            visible: panel.found
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            text: !panel.found ? "" : panel.had && panel.had.version === panel.offer.version
                ? panel.offer.repo + " " + panel.offer.version + " is the version you have."
                : panel.offer.repo + " " + panel.offer.version + " (" + panel.offer.file + ")\n"
                    + "A plugin can do anything you can do on this computer. Install it only if you trust "
                    + "whoever publishes it. Python packages it asks for are downloaded too."
            color: "#ffb020"
            font.pixelSize: 26 * look.textScale
        }

        Row {
            anchors.right: parent.right
            spacing: 12

            Choice {
                theme: panel.theme
                label: panel.found ? "Cancel" : "Close"
                onTapped: panel.close()
            }

            Choice {
                visible: panel.wanted === "" && !panel.found
                theme: panel.theme
                label: "Look"
                on: true
                enabled: !installer.busy
                onTapped: installer.look(address.text)
            }

            Choice {
                visible: panel.found
                theme: panel.theme
                label: !panel.had ? "Install and turn on"
                    : panel.had.version === panel.offer.version ? "Install again" : "Update"
                on: true
                enabled: !installer.busy
                onTapped: installer.install()
            }
        }
    }
}
