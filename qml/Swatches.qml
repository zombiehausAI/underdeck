import QtQuick
import QtQuick.Layouts

// Picks one colour setting: the style's own, a swatch, or any colour.
Setting {
    id: row

    required property string key
    property var colours: ["#000000", "#13233a", "#3a1c2e", "#ece7dd", "#ffffff",
                           "#ff5d73", "#ffb020", "#7ddc6f", "#2fe0c2", "#5cb8ff", "#9d7bff", "#f36fd8"]
    readonly property var current: look.values[key]
    signal custom(string key, string title)

    Choice {
        theme: row.theme
        label: "Style"
        on: row.current === undefined
        onTapped: look.unset(row.key)
    }

    Repeater {
        model: row.colours

        Rectangle {
            id: swatch

            required property string modelData

            implicitWidth: 68
            implicitHeight: 72
            radius: 16
            color: modelData
            border.width: row.current === modelData ? 6 : 2
            border.color: row.current === modelData ? "white" : "#555967"

            MouseArea {
                anchors.fill: parent
                onClicked: look.set(row.key, swatch.modelData)
            }
        }
    }

    Choice {
        theme: row.theme
        label: "Any…"
        onTapped: row.custom(row.key, row.title)
    }

    Item { Layout.fillWidth: true }
}
