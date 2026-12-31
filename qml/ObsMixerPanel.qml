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
        font.pixelSize: 22
    }

    ListView {
        Layout.fillWidth: true
        Layout.fillHeight: true
        orientation: ListView.Horizontal
        clip: true
        spacing: 12
        boundsBehavior: Flickable.StopAtBounds
        model: obsMixer.inputs

        delegate: ObsFader {
            required property string modelData

            theme: panel.theme
            name: modelData
            width: 150
            height: ListView.view.height
        }
    }
}
