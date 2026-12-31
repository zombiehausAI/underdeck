import QtQuick

// A thin rail inside an 80 px tall touch area.
Item {
    id: slide

    required property Theme theme
    property real value: 0 // 0 to 1
    property bool live: true // report while dragging, or only on release
    readonly property real shown: area.pressed ? area.at : value
    property bool onSheet: false // on a dark panel, whatever the style
    signal moved(real value)
    signal released()

    implicitHeight: 80
    opacity: (enabled ? 1 : 0.35) * (onSheet ? 1 : theme.alpha("sliders"))

    Rectangle {
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        height: 12
        radius: 6
        color: slide.onSheet ? "#3a3e4c" : slide.theme.rail

        Rectangle {
            width: parent.width * slide.shown
            height: parent.height
            radius: 6
            color: slide.onSheet ? "#7d9ef0" : slide.theme.accent
        }
    }

    Rectangle {
        x: slide.width * slide.shown - width / 2
        anchors.verticalCenter: parent.verticalCenter
        width: area.pressed ? 44 : 32
        height: width
        radius: width / 2
        color: slide.onSheet ? "#f4f4f6" : slide.theme.ink

        Behavior on width { NumberAnimation { duration: 80 } }
    }

    MouseArea {
        id: area

        property real at: 0

        function track(x) {
            at = Math.max(0, Math.min(1, x / width));
            if (slide.live)
                slide.moved(at);
        }

        anchors.fill: parent
        preventStealing: true
        onPressed: mouse => track(mouse.x)
        onPositionChanged: mouse => track(mouse.x)
        onReleased: {
            if (!slide.live)
                slide.moved(at);
            slide.released();
        }
    }
}
