import QtQuick

// A tab's panels: side by side on the Edge's strip, in two rows on a squarer screen, and one
// under another on a tall one.
Flickable {
    id: page

    property bool wide: true
    property int count: 4
    readonly property int across: !wide ? 1 : width < 2000 && count > 3 ? Math.ceil(count / 2) : count
    readonly property int down: Math.ceil(count / across)
    readonly property real cellWidth: (width - 14 * (across - 1)) / across
    readonly property real cellHeight: wide ? (height - 14 * (down - 1)) / down : 560
    default property alias panels: grid.data

    contentHeight: grid.height
    clip: true
    boundsBehavior: Flickable.StopAtBounds

    Grid {
        id: grid

        columns: page.across
        spacing: 14
    }
}
