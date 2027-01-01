import QtQuick
import QtQuick.Layouts

// Settings that are about the program, not how it looks.
ColumnLayout {
    id: page

    required property Theme theme

    spacing: 6

    Setting {
        theme: page.theme
        title: "Start with desktop"

        Choice {
            theme: page.theme
            label: app.autostart ? "On" : "Off"
            on: app.autostart
            onTapped: app.autostart = !app.autostart
        }
    }

    Setting {
        theme: page.theme
        title: "Download covers"

        Choice {
            theme: page.theme
            label: app.covers ? "On" : "Off"
            on: app.covers
            onTapped: app.covers = !app.covers
        }
    }

    Setting {
        theme: page.theme
        title: "Hardware temps"

        Choice {
            theme: page.theme
            label: app.fahrenheit ? "°F" : "°C"
            onTapped: app.fahrenheit = !app.fahrenheit
        }
    }

    Setting {
        theme: page.theme
        title: "Screen"

        Repeater {
            model: setup.screens

            Choice {
                required property var modelData

                theme: page.theme
                Layout.maximumWidth: 300
                label: modelData.label
                on: modelData.chosen
                onTapped: setup.choose(modelData.connector)
            }
        }
    }

    Setting {
        visible: extraScreens.screens.length > 0 && pluginScreen.offered.length > 0
        theme: page.theme
        title: "Game screens"

        Repeater {
            model: extraScreens.screens

            Choice {
                required property var modelData

                theme: page.theme
                Layout.maximumWidth: 300
                label: modelData.label
                on: modelData.chosen
                onTapped: extraScreens.toggle(modelData.connector)
            }
        }
    }

    Setting {
        visible: setup.needsTouch
        theme: page.theme
        title: "Touch"

        Choice {
            theme: page.theme
            label: "Match to the Edge"
            onTapped: setup.setUpTouch()
        }
    }

    Setting {
        theme: page.theme
        title: "Updates"

        Choice {
            theme: page.theme
            label: updater.automatic ? "Check daily" : "Off"
            on: updater.automatic
            onTapped: updater.automatic = !updater.automatic
        }

        Choice {
            theme: page.theme
            label: "Check now"
            onTapped: updater.check()
        }

        Label {
            theme: page.theme
            Layout.fillWidth: true
            text: "Version " + updater.current + (updater.status ? " · " + updater.status : "")
                + (updater.canInstall ? "" : " · built from source")
            color: "#a9abb6"
            opacity: 1
            font.pixelSize: 24 * look.textScale
        }
    }

    Setting {
        theme: page.theme
        title: "OBS"

        Label {
            theme: page.theme
            Layout.fillWidth: true
            text: obs.help || (obs.connected ? "Connected." : "Waiting for OBS to start.")
            color: "#a9abb6"
            opacity: 1
            font.pixelSize: 24 * look.textScale
        }
    }

    Setting {
        theme: page.theme
        title: "Underdeck"

        Choice {
            theme: page.theme
            label: "Hide"
            onTapped: app.hide()
        }

        Choice {
            theme: page.theme
            label: "Quit"
            onTapped: app.quit()
        }
    }

    Item { Layout.fillHeight: true }
}
