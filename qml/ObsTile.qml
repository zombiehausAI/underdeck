import QtQuick

// Recording, clips, streaming and scenes in OBS. Going live and ending a stream take two taps.
Rectangle {
    id: tile

    required property Theme theme
    signal pickScene()
    signal pickReplay()
    property bool sure: false

    radius: theme.corner * 0.75
    color: theme.card

    Timer {
        id: doubt

        interval: 3000
        onTriggered: tile.sure = false
    }

    Row {
        id: row

        anchors.fill: parent
        anchors.margins: 8
        spacing: 8

        ActionButton {
            theme: tile.theme
            width: (row.width - 24) / 4
            height: row.height
            on: obs.recording
            label: obs.recording ? "Recording" : "Record"
            icon: "M12 5a7 7 0 1 0 0 14 7 7 0 0 0 0-14z"
            onTapped: obs.toggleRecord()
        }

        // With a replay buffer running, a tap saves what just happened. Hold to change it.
        ActionButton {
            theme: tile.theme
            width: (row.width - 24) / 4
            height: row.height
            on: obs.saved
            label: obs.help ? "Restart OBS" : obs.saved ? "Saved" : !obs.replaying ? "Replay off"
                : obs.replaySeconds >= 60 ? "Clip " + obs.replaySeconds / 60 + "m"
                : obs.replaySeconds ? "Clip " + obs.replaySeconds + "s" : "Clip"
            icon: "M12 5V1L7 6l5 5V7a6 6 0 1 1-6 6H4a8 8 0 1 0 8-8z"
            onTapped: obs.replaying ? obs.saveClip() : tile.pickReplay()
            onHeld: tile.pickReplay()
        }

        ActionButton {
            theme: tile.theme
            width: (row.width - 24) / 4
            height: row.height
            on: obs.streaming || tile.sure
            label: tile.sure ? (obs.streaming ? "Tap to end" : "Tap to go live") : obs.streaming ? "Live" : "Stream"
            icon: "M12 10a2 2 0 1 0 0 4 2 2 0 0 0 0-4zM7.800 7.800L6.400 6.400a8 8 0 0 0 0 11.200l1.400-1.400a6 6 0 0 1 0-8.400zM16.200 7.800a6 6 0 0 1 0 8.400l1.400 1.400a8 8 0 0 0 0-11.200z"
            onTapped: {
                if (tile.sure)
                    obs.toggleStream();
                tile.sure = !tile.sure;
                doubt.restart();
            }
        }

        ActionButton {
            theme: tile.theme
            width: (row.width - 24) / 4
            height: row.height
            label: obs.scene || "Scene"
            icon: "M3 5h18v11H3zM8 18h8v2H8z"
            onTapped: tile.pickScene()
        }
    }
}
