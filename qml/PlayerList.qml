import QtQuick

// The players on offer; the one shown is highlighted. The padlock keeps it shown.
Row {
    id: list

    required property Theme theme

    spacing: 14
    clip: true

    // First, so that a long row of players never pushes it off.
    Btn {
        objectName: "lock"
        theme: list.theme
        visible: media.locked || media.names.length > 0
        width: 72
        height: 72
        iconSize: 36
        icon: media.locked
            ? "M7 10V8a5 5 0 0 1 10 0v2h2v11H5V10zm2 0h6V8a3 3 0 0 0-6 0z"
            : "M7 10V8a5 5 0 0 1 9.9-1h-2.1A3 3 0 0 0 9 8v2h10v11H5V10z"
        color: media.locked ? theme.ink : theme.chip
        ink: media.locked ? theme.background : theme.ink
        onTapped: media.toggleLock()
    }

    // The locked player is closed: say which one the lock is for.
    Label {
        theme: list.theme
        visible: media.waiting
        height: 72
        width: Math.min(implicitWidth, 320)
        verticalAlignment: Text.AlignVCenter
        text: "Waiting for " + media.lockedName
        color: list.theme.dim
        font.pixelSize: 24 * look.textScale
    }

    Repeater {
        model: media.names

        Btn {
            required property string modelData
            required property int index

            theme: list.theme
            label: modelData
            width: Math.min(implicitWidth, 260)
            color: index === media.index ? theme.ink : theme.chip
            ink: index === media.index ? theme.background : theme.ink
            onTapped: media.pick(index)
        }
    }
}
