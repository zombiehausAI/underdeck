import QtQuick
import "layouts.js" as Layouts

// One plugin: on or off, its settings together, and apart from those its updates and removal.
Rectangle {
    id: row

    required property Theme theme
    required property var plugin
    property bool picking: false
    signal pickWidgets()
    signal update()

    property string asking: "" // "on" or "remove", while waiting for a yes
    readonly property bool hasScreen: plugin.pages.length > 0
    readonly property string newer: pluginChecker.available[plugin.id] ?? ""
    // Every width is worked out from the row's own, so nothing can size itself from itself.
    readonly property bool wide: width >= 1300 * look.textScale
    readonly property real inner: width - 12
    readonly property real nameWidth: wide ? 400 * look.textScale : inner
    readonly property real settingsLeft: wide ? nameWidth + 20 : 0
    readonly property real below: wide ? 0 : name.height + 10

    height: content.height + 12
    radius: 22
    color: "#20222b"

    Column {
        id: content

        x: 6
        y: 6
        width: row.inner
        spacing: 10

        Item {
            width: parent.width
            height: Math.max(name.height, row.below + Math.max(settings.height, upkeep.height))

            Item {
                id: name

                width: row.nameWidth
                height: 72

                Choice {
                    id: toggle

                    theme: row.theme
                    width: 104
                    label: row.plugin.enabled ? "On" : "Off"
                    on: row.plugin.enabled
                    onTapped: {
                        if (row.plugin.enabled)
                            plugins.setEnabled(row.plugin.id, false);
                        else
                            row.asking = "on";
                    }
                }

                Column {
                    x: toggle.width + 16
                    width: parent.width - x
                    anchors.verticalCenter: parent.verticalCenter

                    Label {
                        theme: row.theme
                        width: parent.width
                        text: row.plugin.name
                        elide: Text.ElideRight
                        color: "#f4f4f6"
                        opacity: 1
                        font.pixelSize: 28 * look.textScale
                        font.weight: Font.DemiBold
                    }

                    Label {
                        theme: row.theme
                        width: parent.width
                        text: row.plugin.error || row.plugin.version || "added by hand"
                        elide: Text.ElideRight
                        color: row.plugin.error ? "#ffb020" : "#a9abb6"
                        opacity: 1
                        font.pixelSize: 20 * look.textScale
                    }
                }
            }

            // Settings: how it behaves.
            Flow {
                id: settings

                x: row.settingsLeft
                y: row.below
                width: row.inner - x - upkeep.width - 20
                spacing: 8

                Choice {
                    visible: row.plugin.enabled && row.plugin.fields.length > 0
                    theme: row.theme
                    label: "Settings"
                    onTapped: pluginScreen.ask("settings:" + row.plugin.id)
                }

                Choice {
                    visible: row.plugin.enabled && row.hasScreen
                    theme: row.theme
                    label: "Opens with its game"
                    on: row.plugin.takeover
                    onTapped: plugins.setTakeover(row.plugin.id, !row.plugin.takeover)
                }

                Choice {
                    visible: row.plugin.enabled && row.hasScreen
                    theme: row.theme
                    label: "Widgets · " + row.plugin.widgets.length
                    on: row.picking
                    onTapped: row.pickWidgets()
                }

                Choice {
                    visible: row.plugin.enabled && row.plugin.needsPackages
                    theme: row.theme
                    label: row.plugin.installing ? "Installing packages…" : "Install its packages"
                    enabled: !row.plugin.installing
                    onTapped: row.plugin.installPackages()
                }
            }

            // Upkeep: what it is, not how it behaves.
            Row {
                id: upkeep

                x: row.inner - width
                y: row.below
                spacing: 12

                Choice {
                    visible: row.newer !== ""
                    theme: row.theme
                    label: "Update to " + row.newer
                    color: "#4a6fd6"
                    ink: "#f4f4f6"
                    onTapped: row.update()
                }

                Choice {
                    theme: row.theme
                    label: "Remove"
                    ink: "#ff8a8a"
                    on: false
                    onTapped: row.asking = "remove"
                }
            }
        }

        Item {
            width: parent.width
            height: visible ? Math.max(question.height, answers.height) : 0
            visible: row.asking !== ""

            Label {
                id: question

                theme: row.theme
                width: parent.width - answers.width - 12
                anchors.verticalCenter: parent.verticalCenter
                text: row.asking === "remove"
                    ? "Remove “" + row.plugin.name + "”? Its folder is deleted. Your settings for it, and anything it installed elsewhere, stay."
                    : "“" + row.plugin.name + "” can do anything you can do on this computer."
                        + (row.plugin.needsPackages ? " The Python packages it asks for are downloaded too." : "")
                wrapMode: Text.WordWrap
                color: "#ffb020"
                opacity: 1
                font.pixelSize: 24 * look.textScale
            }

            Row {
                id: answers

                x: parent.width - width
                spacing: 12

                Choice {
                    theme: row.theme
                    label: row.asking === "remove" ? "Yes, remove" : "Turn on"
                    onTapped: {
                        const what = row.asking;
                        row.asking = "";
                        if (what === "remove") {
                            plugins.remove(row.plugin.id);
                        } else {
                            plugins.setEnabled(row.plugin.id, true);
                            row.plugin.installPackages(); // does nothing when it needs none
                        }
                    }
                }

                Choice {
                    theme: row.theme
                    label: "Cancel"
                    onTapped: row.asking = ""
                }
            }
        }

        Flow {
            width: parent.width
            visible: row.picking && row.plugin.enabled
            spacing: 8

            Label {
                theme: row.theme
                width: parent.width
                text: "Widgets on its screen. " + row.plugin.name + " decides where they go."
                color: "#a9abb6"
                opacity: 1
                font.pixelSize: 22 * look.textScale
            }

            Repeater {
                model: ["media", "clock"].concat(monitor.ids, "obs", "actions", "notifications",
                    "batteries", "game", Layouts.optional,
                    plugins.active.map(id => "plugin-" + id))

                Choice {
                    required property string modelData

                    theme: row.theme
                    label: Layouts.tileName(modelData, monitor.readings)
                    on: row.plugin.widgets.indexOf(modelData) >= 0
                    onTapped: plugins.toggleWidget(row.plugin.id, modelData)
                }
            }
        }
    }
}
