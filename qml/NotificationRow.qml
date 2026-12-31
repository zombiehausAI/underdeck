import QtQuick

// One notification: who and when on the first line, what it says below.
Column {
    id: row

    required property Theme theme
    required property var item
    property color ink: theme.ink
    property int size: 24
    property int lines: 1 // for the body

    Label {
        theme: row.theme
        width: parent.width
        // A narrow tile keeps the room for who and what.
        text: (width > 360 ? Qt.formatTime(row.item.time, look.values["clock.12h"] ? "h:mm ap" : "HH:mm") + "  " : "")
            + (row.item.app ? row.item.app + " · " : "") + row.item.title
        color: row.ink
        font.pixelSize: row.size * look.textScale
        font.weight: Font.DemiBold
    }

    Label {
        theme: row.theme
        width: parent.width
        visible: text !== ""
        text: row.item.body
        color: row.ink
        opacity: 0.75
        wrapMode: Text.Wrap
        maximumLineCount: row.lines
        font.pixelSize: (row.size - 3) * look.textScale
    }
}
