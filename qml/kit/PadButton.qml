import QtQuick

// A cockpit button. With holdSeconds it acts only after being held that long, and fills
// while you wait: for things nobody should do by brushing the screen.
Rectangle {
    id: pad

    required property var theme
    property string label: ""
    property bool active: false
    property bool danger: false
    property real holdSeconds: 0
    property real held: 0 // 0 to 1
    readonly property color tone: danger ? theme.danger : theme.accent
    signal tapped()

    implicitWidth: 180
    implicitHeight: 90
    radius: 8
    color: active ? tone : theme.chip
    border.width: 2
    border.color: Qt.alpha(tone, 0.7)
    opacity: enabled ? 1 : 0.35
    scale: area.pressed ? 0.95 : 1

    Behavior on scale { NumberAnimation { duration: 80 } }

    Rectangle {
        width: parent.width * pad.held
        height: parent.height
        radius: parent.radius
        color: pad.tone
        opacity: 0.55
    }

    Text {
        anchors.centerIn: parent
        width: parent.width - 16
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        maximumLineCount: 2
        elide: Text.ElideRight
        textFormat: Text.PlainText
        text: pad.label
        color: pad.active ? pad.theme.accentInk : pad.theme.ink
        font.family: pad.theme.font
        font.pixelSize: 24 * look.textScale
        font.weight: Font.DemiBold
    }

    NumberAnimation {
        id: filling

        target: pad
        property: "held"
        from: 0
        to: 1
        duration: pad.holdSeconds * 1000
        onFinished: {
            pad.held = 0;
            pad.tapped();
        }
    }

    MouseArea {
        id: area

        anchors.fill: parent
        onPressed: {
            if (pad.holdSeconds > 0)
                filling.restart();
        }
        // Lifting or sliding off before it is full does nothing.
        onReleased: {
            filling.stop();
            pad.held = 0;
        }
        onExited: {
            filling.stop();
            pad.held = 0;
        }
        onCanceled: {
            filling.stop();
            pad.held = 0;
        }
        onClicked: {
            if (pad.holdSeconds <= 0)
                pad.tapped();
        }
    }
}
