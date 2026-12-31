import QtQuick

// A tab's panels: side by side on a wide screen, one under another on a tall one.
Flickable {
    id: page

    property bool wide: true
    property int count: 4
    readonly property real cellWidth: wide ? (width - 14 * (count - 1)) / count : width
    readonly property real cellHeight: wide ? height : 560
    default property alias panels: grid.data

    contentHeight: grid.height
    clip: true
    boundsBehavior: Flickable.StopAtBounds

    Grid {
        id: grid

        columns: page.wide ? page.count : 1
        spacing: 14
    }
}
