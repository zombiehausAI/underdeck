import QtQuick
import QtQuick.Layouts

// Mute, system volume and the output device.
RowLayout {
    id: sound

    required property Theme theme
    signal pickOutput()

    spacing: 24
    visible: volume.ready

    Btn {
        theme: sound.theme
        icon: volume.muted
            ? "M4 9h4l5-4v14l-5-4H4zM15.5 10l1-1 2 2 2-2 1 1-2 2 2 2-1 1-2-2-2 2-1-1 2-2z"
            : "M4 9h4l5-4v14l-5-4H4zM16 8c2 2 2 6 0 8l-1-1c1.4-1.5 1.4-4.5 0-6z"
        onTapped: volume.toggleMute()
    }

    Slide {
        Layout.fillWidth: true
        theme: sound.theme
        value: Math.min(1, volume.level)
        opacity: (volume.muted ? 0.35 : 1) * sound.theme.alpha("sliders")
        onMoved: at => volume.setLevel(at)
    }

    Btn {
        Layout.maximumWidth: Math.min(460, sound.width * 0.45)
        theme: sound.theme
        label: volume.output
        onTapped: sound.pickOutput()
    }
}
