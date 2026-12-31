import QtQuick

// The music, drawn in the style the user picked, at whatever size it is given. Listening is
// up to whoever shows it.
Loader {
    id: visualiser

    required property Theme theme
    readonly property string style: look.values.visualiser ?? "bars"
    // What there is to pick from.
    readonly property var styles: [["bars", "Bars"], ["mirror", "Mirrored bars"], ["dots", "Lights with peaks"],
                                   ["wave", "Wave"], ["pulse", "Pulse"], ["radial", "Ring"]]

    sourceComponent: ({ wave: wave, pulse: pulse, radial: radial, dots: dots })[style] ?? bars

    Component { id: bars; VisBars { theme: visualiser.theme; mirrored: visualiser.style === "mirror" } }
    Component { id: dots; VisDots { theme: visualiser.theme } }
    Component { id: wave; VisWave { theme: visualiser.theme } }
    Component { id: pulse; VisPulse { theme: visualiser.theme } }
    Component { id: radial; VisRadial { theme: visualiser.theme } }
}
