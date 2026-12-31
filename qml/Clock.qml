import QtQuick

// Time and date, side by side in a short space and stacked in a tall one.
Item {
    id: clock

    required property Theme theme
    property color ink: theme.ink
    property bool big: false // fills its space, for a screen that is mostly clock
    property date now: new Date()
    readonly property bool stacked: big || height > 200
    readonly property bool narrow: !stacked && width < 480 // date under a smaller time
    readonly property string format: (look.values["clock.12h"] ? "h:mm" : "HH:mm")
        + (look.values["clock.seconds"] ? ":ss" : "") + (look.values["clock.12h"] ? " ap" : "")

    Timer {
        interval: 1000
        running: true
        repeat: true
        onTriggered: clock.now = new Date()
    }

    Label {
        id: time

        theme: clock.theme
        width: parent.width
        text: Qt.formatTime(clock.now, clock.format)
        color: clock.ink
        font.pixelSize: clock.big ? clock.height * 0.6
            : (clock.stacked ? 150 : clock.narrow ? 64 : 80) * look.textScale
        font.weight: clock.stacked ? Font.ExtraLight : Font.Light
        fontSizeMode: Text.HorizontalFit
    }

    Label {
        theme: clock.theme
        anchors.left: parent.left
        anchors.leftMargin: clock.stacked || clock.narrow ? 0 : time.contentWidth + 26
        // Under the time when stacked, otherwise on the same baseline.
        y: clock.stacked ? time.height : clock.narrow ? time.height - 8 : time.baselineOffset - baselineOffset
        width: parent.width - anchors.leftMargin
        text: weather.text ? Qt.formatDate(clock.now, "ddd d MMM") + " · " + weather.text
            : Qt.formatDate(clock.now, "ddd d MMMM")
        color: clock.theme.fade(clock.ink, 0.72)
        font.pixelSize: (clock.big ? 44 : clock.narrow ? 24 : 30) * look.textScale
        fontSizeMode: Text.HorizontalFit // the weather can make it long
        minimumPixelSize: 18
    }
}
