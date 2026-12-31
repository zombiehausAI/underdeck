import QtQuick

// Dims the screen between two hours. The first touch only brightens it again, for a while,
// so that nothing is pressed by someone who could not see it.
Rectangle {
    id: shade

    property date now: new Date()
    readonly property int hour: now.getHours()
    readonly property bool night: app.dimFrom <= app.dimTo ? hour >= app.dimFrom && hour < app.dimTo
        : hour >= app.dimFrom || hour < app.dimTo
    readonly property bool dimming: app.dimLevel > 0 && night && !wake.running

    color: "black"
    opacity: dimming ? app.dimLevel / 100 : 0
    visible: opacity > 0

    Behavior on opacity { NumberAnimation { duration: 400 } }

    Timer {
        interval: 15000
        running: true
        repeat: true
        onTriggered: shade.now = new Date()
    }

    Timer {
        id: wake

        interval: 30000
    }

    MouseArea {
        anchors.fill: parent
        enabled: shade.dimming
        onPressed: wake.restart()
    }
}
