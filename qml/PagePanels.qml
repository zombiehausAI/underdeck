import QtQuick
import QtQuick.Layouts

// Which parts show, and arranging them.
ColumnLayout {
    id: page

    required property Theme theme
    required property string prefix
    signal arrange()

    spacing: 24

    Flow {
        Layout.fillWidth: true
        spacing: 12

        Repeater {
            model: monitor.ids.concat("timer", "obs", "actions")

            Choice {
                required property string modelData

                theme: page.theme
                label: ({ actions: "Quick actions", timer: "Timer", obs: "OBS" })[modelData]
                    ?? monitor.readings[modelData].name
                on: look.values["hide." + modelData] !== true
                onTapped: look.set("hide." + modelData, on)
            }
        }
    }

    Flow {
        Layout.fillWidth: true
        spacing: 12

        Repeater {
            model: [["Cover art", "art"], ["Players", "players"], ["Title", "title"], ["Seek bar", "seek"],
                    ["Play buttons", "transport"], ["Volume", "sound"]]

            Choice {
                required property var modelData
                readonly property var place: look.values[page.prefix + modelData[1]] ?? ({})

                theme: page.theme
                label: modelData[0]
                on: !place.gone
                onTapped: look.set(page.prefix + modelData[1], Object.assign({}, place, { gone: on }))
            }
        }
    }

    Setting {
        theme: page.theme
        title: "Layout"

        Choice {
            theme: page.theme
            label: "Move and resize"
            onTapped: page.arrange()
        }

        Choice {
            theme: page.theme
            label: "Reset this style's layout"
            onTapped: look.removePrefix(page.prefix)
        }
    }

    Item { Layout.fillHeight: true }
}
