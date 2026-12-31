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
            model: ["cockpit", "aurora", "paper", "ambient"]

            Choice {
                required property string modelData

                theme: page.theme
                label: modelData[0].toUpperCase() + modelData.slice(1)
                on: page.theme.style === modelData
                onTapped: look.set("style", modelData)
            }
        }
    }

    Setting {
        theme: page.theme
        title: "Theme"

        Flow {
            Layout.fillWidth: true
            spacing: 12

            Repeater {
                model: [{ name: "Plain style", values: {} }].concat(look.themes())

                Choice {
                    required property var modelData

                    theme: page.theme
                    label: modelData.name
                    // On while everything the theme set is still as it set it.
                    on: Object.keys(modelData.values).length > 0
                        && Object.keys(modelData.values).every(key => look.values[key] === modelData.values[key]
                            || key === "card" && page.theme.style === "paper")
                    onTapped: look.applyTheme(modelData.values)
                }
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
