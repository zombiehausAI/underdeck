import QtQuick
import QtQuick.Layouts

// One fader for each audio input of OBS; swipe sideways for more.
ColumnLayout {
    id: panel

    required property Theme theme

    spacing: 12

    Label {
        theme: panel.theme
        text: "Audio mixer"
        color: "#a9abb6"
        opacity: 1
        font.pixelSize: 22 * look.textScale
    }

    ListView {
        Layout.fillWidth: true
        Layout.fillHeight: true
        orientation: ListView.Horizontal
        clip: true
        spacing: 12
        boundsBehavior: Flickable.StopAtBounds
        model: obsMixer.inputs

        // The fader follows the cube root of the volume, as the one in OBS does, so that the
        // quiet end has room.
        delegate: Fader {
            id: fader

            required property string modelData
            readonly property var input: obsMixer.state[modelData] ?? ({})

            theme: panel.theme
            name: modelData
            muted: input.muted === true
            value: Math.cbrt(input.volume ?? 0)
            peak: obsMixer.levels[modelData] ?? -100
            reading: fader.position > 0 ? (input.db ?? 0).toFixed(0) + " dB" : "Off"
            width: 150
            height: ListView.view.height
            onMoved: to => obsMixer.setVolume(modelData, to * to * to)
            onMuteTapped: obsMixer.toggleMute(modelData)
        }
    }
}
