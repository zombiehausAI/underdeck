import QtQuick

// What is coming up; tap for the month.
Rectangle {
    id: tile

    required property Theme theme
    signal open()
    readonly property var coming: calendar.events.filter(event => !event.over)

    function when(event) {
        const today = new Date(), day = event.start;
        const same = day.toDateString() === today.toDateString() || day < today;
        // Not Qt.formatDate: it reads the date in UTC, which moves evenings to the next day.
        const name = same ? "Today" : day.toLocaleDateString(Qt.locale(), "ddd d");
        return event.allDay ? name : name + " " + Qt.formatTime(day, look.values["clock.12h"] ? "h:mm ap" : "HH:mm");
    }

    radius: theme.corner * 0.75
    color: theme.card
    clip: true

    Label {
        theme: tile.theme
        anchors.centerIn: parent
        width: parent.width - 32
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        visible: tile.coming.length === 0
        text: calendar.count ? "Nothing coming up" : "Tap to add your calendar"
        color: tile.theme.dim
        font.pixelSize: 22 * look.textScale
    }

    Column {
        x: 20
        width: parent.width - 40
        anchors.verticalCenter: parent.verticalCenter
        spacing: 6

        Repeater {
            model: tile.coming.slice(0, Math.max(1, Math.floor((tile.height - 8) / 56)))

            // A fixed height, with the lines placed by their baselines, so no font overflows.
            Item {
                id: entry

                required property var modelData

                width: parent.width
                height: 50

                Label {
                    theme: tile.theme
                    y: 18 - baselineOffset
                    width: parent.width
                    text: tile.when(entry.modelData)
                    color: tile.theme.accent
                    font.pixelSize: 18 * look.textScale
                }

                Label {
                    theme: tile.theme
                    y: 43 - baselineOffset
                    width: parent.width
                    text: entry.modelData.title
                    font.pixelSize: 22 * look.textScale
                }
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        onClicked: tile.open()
    }
}
