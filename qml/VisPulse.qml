import QtQuick

// A heart of sound: the middle swells with the bass, the rings with the voices and the highs.
Item {
    id: pulse

    required property Theme theme
    readonly property real side: Math.min(width, height)

    function loudness(from, to) {
        let sum = 0;
        for (let i = from; i < to; ++i)
            sum += spectrum.levels[i] ?? 0;
        return sum / (to - from);
    }

    component Circle: Rectangle {
        anchors.centerIn: parent
        height: width
        radius: width / 2
        antialiasing: true
    }

    Circle { // the highs
        width: pulse.side * (0.55 + 0.45 * pulse.loudness(15, 24))
        color: "transparent"
        border.width: 2
        border.color: Qt.alpha(pulse.theme.accent, 0.3)
    }

    Circle { // the voices
        width: pulse.side * (0.4 + 0.5 * pulse.loudness(6, 15))
        color: "transparent"
        border.width: 4
        border.color: Qt.alpha(pulse.theme.accent, 0.6)
    }

    Circle { // the beat
        width: pulse.side * (0.18 + 0.6 * Math.pow(pulse.loudness(0, 6), 2))
        color: pulse.theme.accent
    }
}
