import QtQuick
import QtQuick.Layouts

// Style, shape and clock.
ColumnLayout {
    id: page

    required property Theme theme

    spacing: 12

    Setting {
        theme: page.theme
        title: "Style"

        Repeater {
            model: ["aurora", "cockpit", "paper"]

            Choice {
                required property string modelData

                theme: page.theme
                label: modelData[0].toUpperCase() + modelData.slice(1)
                on: page.theme.style === modelData
                onTapped: look.set("style", modelData)
            }
        }
    }

    Range {
        theme: page.theme
        title: "Corner rounding"
        key: "corner"
        to: 80
        fallback: page.theme.base.corner
    }

    Setting {
        theme: page.theme
        title: "Clock"

        Choice {
            theme: page.theme
            label: "12-hour"
            on: look.values["clock.12h"] === true
            onTapped: look.set("clock.12h", !on)
        }

        Choice {
            theme: page.theme
            label: "Seconds"
            on: look.values["clock.seconds"] === true
            onTapped: look.set("clock.seconds", !on)
        }
    }

    Item { Layout.fillHeight: true }
}
