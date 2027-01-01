import QtQuick
import QtQuick.Layouts
import "layouts.js" as Layouts

// Which parts show, and arranging them.
ColumnLayout {
    id: page

    required property Theme theme
    required property string prefix
    signal arrange()

    spacing: 24

    // Each tap moves a tile on: page 1, 2, 3, hidden.
    Flow {
        Layout.fillWidth: true
        spacing: 12

        Repeater {
            model: monitor.ids.concat(plugins.active.map(id => "plugin-" + id), "batteries", "notifications", Layouts.optional, "obs", "actions")

            Choice {
                required property string modelData
                // Some tiles stay off until asked for.
                readonly property bool gone: Layouts.optional.indexOf(modelData) >= 0
                    ? look.values["hide." + modelData] !== false : look.values["hide." + modelData] === true
                readonly property int number: look.values["page." + modelData] ?? 1
                readonly property string name: Layouts.tileName(modelData, monitor.readings)

                theme: page.theme
                label: name + (gone ? "" : " · " + number)
                on: !gone
                onTapped: {
                    if (gone) {
                        look.set("hide." + modelData, false);
                        look.set("page." + modelData, 1);
                    } else if (number < 3) {
                        look.set("page." + modelData, number + 1);
                    } else {
                        look.set("hide." + modelData, true);
                    }
                }
            }
        }
    }

    Label {
        theme: page.theme
        text: "The number is the tile's page. On the dashboard, swipe across the tiles or tap the dots."
        color: "#a9abb6"
        opacity: 1
        font.pixelSize: 22 * look.textScale
    }

    Flow {
        Layout.fillWidth: true
        spacing: 12

        Choice {
            id: player

            theme: page.theme
            label: "Media player"
            on: look.values["hide.media"] !== true
            onTapped: look.set("hide.media", on)
        }

        Repeater {
            model: [["Cover art", "art"], ["Players", "players"], ["Title", "title"], ["Seek bar", "seek"],
                    ["Play buttons", "transport"], ["Volume", "sound"]]

            Choice {
                required property var modelData
                readonly property var place: look.values[page.prefix + modelData[1]] ?? ({})

                theme: page.theme
                label: modelData[0]
                // The volume is the computer's, so it stays without the player.
                visible: player.on || modelData[1] === "sound"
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
