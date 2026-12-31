import QtQuick
import QtQuick.Layouts

// How solid each part is: 100 is solid, 0 is invisible.
GridLayout {
    id: page

    required property Theme theme

    columns: width > 1200 ? 2 : 1
    columnSpacing: 48
    rowSpacing: 16

    Repeater {
        model: [["Background", "background"], ["Cards", "cards"], ["Buttons", "buttons"],
                ["Seek and volume", "sliders"], ["Cover art", "art"], ["Text", "text"],
                ["Graphs and dials", "graphs"]]

        Range {
            required property var modelData

            theme: page.theme
            title: modelData[0]
            key: "alpha." + modelData[1]
            fallback: 100
        }
    }

    Range {
        theme: page.theme
        title: "Card strength"
        key: "card"
        fallback: page.theme.base.card
    }

    Item {
        Layout.fillHeight: true
        Layout.columnSpan: page.columns
    }
}
