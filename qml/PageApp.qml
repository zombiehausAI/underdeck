import QtQuick
import QtQuick.Layouts

// Settings that are about the program, not how it looks.
ColumnLayout {
    id: page

    required property Theme theme

    spacing: 16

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
