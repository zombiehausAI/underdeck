import QtQuick

// One key. It is down for as long as a finger is on it, so several can be held together.
Rectangle {
    id: key

    required property Theme theme
    property string label: ""
    property string above: "" // what Shift would type
    property bool lit: false
    property bool locked: false
    signal pressed()
    signal released()

    radius: theme.corner * 0.35
    color: lit ? "#f4f4f6" : "#22252f"
    border.width: locked ? 4 : 0
    border.color: theme.accent
    scale: area.down ? 0.94 : 1

    Rectangle {
        anchors.fill: parent
        radius: parent.radius
        color: "white"
        opacity: area.down ? 0.22 : 0
    }

    Text {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: key.above ? key.height * 0.1 : 0
        width: parent.width - 4
        horizontalAlignment: Text.AlignHCenter
        fontSizeMode: Text.HorizontalFit // narrow keys, as when the screen stands upright
        minimumPixelSize: 8
        text: key.label
        textFormat: Text.PlainText
        color: key.lit ? "#14130f" : "#f4f4f6"
        font.family: key.theme.font
        font.pixelSize: Math.min((key.label.length > 1 ? 22 : 34) * look.textScale, key.height * 0.42)
    }

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 4
        text: key.above
        textFormat: Text.PlainText
        color: key.lit ? "#14130f" : "#8f93a3"
        font.family: key.theme.font
        font.pixelSize: Math.min(18 * look.textScale, key.height * 0.22)
    }

    MultiPointTouchArea {
        id: area

        property bool down: false

        function lift() {
            if (down) {
                down = false;
                key.released();
            }
        }

        anchors.fill: parent
        maximumTouchPoints: 1
        onPressed: {
            down = true;
            key.pressed();
        }
        onReleased: lift()
        onCanceled: lift()
    }
}
