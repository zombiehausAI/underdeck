import QtQuick
import QtQuick.Layouts

ColumnLayout {
    id: page

    required property Theme theme
    property bool mixing: false

    function mix(key, title) {
        mixer.open(key, title);
        mixing = true;
    }

    spacing: 12

    ColourMixer {
        id: mixer

        visible: page.mixing
        Layout.fillWidth: true
        theme: page.theme
        onDone: page.mixing = false
    }

    Repeater {
        model: [["Background", "bg.color"], ["Accent", "accent"], ["Text", "ink"],
                ["CPU and network", "tone.cpu"], ["GPU", "tone.gpu"], ["Memory", "tone.ram"]]

        Swatches {
            required property var modelData

            visible: !page.mixing
            theme: page.theme
            title: modelData[0]
            key: modelData[1]
            onCustom: (key, title) => page.mix(key, title)
        }
    }

    Item { Layout.fillHeight: true }
}
