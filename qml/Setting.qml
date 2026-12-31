import QtQuick
import QtQuick.Layouts

// A labelled row in the settings panel.
RowLayout {
    id: setting

    required property Theme theme
    property string title: ""

    Layout.fillWidth: true
    spacing: 12

    Label {
        theme: setting.theme
        Layout.preferredWidth: 260
        text: setting.title
        color: "#a9abb6"
        opacity: 1
        font.pixelSize: 26 * look.textScale
    }
}
