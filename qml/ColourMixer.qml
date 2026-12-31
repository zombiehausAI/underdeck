import QtQuick
import QtQuick.Layouts

// Any colour at all, by hue, strength and brightness. No typing needed.
ColumnLayout {
    id: mixer

    required property Theme theme
    property string key
    property string title
    property real hue: 0
    property real strength: 0.7
    property real light: 0.9
    signal done()

    function open(name, heading) {
        key = name;
        title = heading;
        const now = look.values[name];
        if (now !== undefined) {
            const c = Qt.color(now);
            hue = Math.max(0, c.hsvHue);
            strength = c.hsvSaturation;
            light = c.hsvValue;
        }
    }

    function apply() {
        look.set(key, Qt.hsva(hue, strength, light, 1).toString());
    }

    spacing: 8

    component Channel: Setting {
        id: channel

        property real value
        signal picked(real at)

        theme: mixer.theme

        Slide {
            Layout.fillWidth: true
            theme: mixer.theme
            onSheet: true
            value: channel.value
            onMoved: at => channel.picked(at)
        }
    }

    Channel { title: "Hue"; value: mixer.hue; onPicked: at => { mixer.hue = at; mixer.apply(); } }
    Channel { title: "Strength"; value: mixer.strength; onPicked: at => { mixer.strength = at; mixer.apply(); } }
    Channel { title: "Brightness"; value: mixer.light; onPicked: at => { mixer.light = at; mixer.apply(); } }

    Setting {
        theme: mixer.theme
        title: mixer.title

        Rectangle {
            implicitWidth: 200
            implicitHeight: 72
            radius: 16
            color: Qt.hsva(mixer.hue, mixer.strength, mixer.light, 1)
            border.width: 2
            border.color: "white"
        }

        Choice {
            theme: mixer.theme
            label: "Done"
            onTapped: mixer.done()
        }
    }
}
