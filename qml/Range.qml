import QtQuick
import QtQuick.Layouts

// A slider bound to one numeric setting.
RowLayout {
    id: range

    required property Theme theme
    required property string key
    property string title: ""
    property real from: 0
    property real to: 100
    property real fallback: 0
    readonly property real value: look.values[key] ?? fallback

    Layout.fillWidth: true
    spacing: 16

    Label {
        theme: range.theme
        Layout.preferredWidth: 260
        text: range.title
        color: "#a9abb6"
        opacity: 1
        font.pixelSize: 26 * look.textScale
    }

    Slide {
        Layout.fillWidth: true
        theme: range.theme
        onSheet: true
        value: (range.value - range.from) / (range.to - range.from)
        onMoved: at => look.set(range.key, Math.round(range.from + at * (range.to - range.from)))
    }

    Label {
        theme: range.theme
        Layout.preferredWidth: 70
        text: Math.round(range.value)
        color: "#f4f4f6"
        opacity: 1
        font.pixelSize: 26 * look.textScale
    }
}
