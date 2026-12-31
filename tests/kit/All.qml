import QtQuick
import "qrc:/qml/kit" as Kit

// Every part of the kit at once, so a mistake in any of them is caught.
Item {
    id: page

    property var plugin
    property var theme

    Kit.Skin { id: skin; accent: "#48e68b" }

    // The settings panel loads with it.
    Component.onCompleted: pluginScreen.ask("settings:kit")

    Grid {
        anchors.fill: parent
        columns: 4

        Kit.ExitButton { theme: skin }
        Kit.PageTabs { theme: skin; plugin: page.plugin }
        Kit.Frame { width: 300; height: 200; theme: skin; title: "Frame" }
        Kit.Gauge { width: 200; height: 200; theme: skin; value: 40 }
        Kit.SegmentBar { width: 300; theme: skin; value: 0.5 }
        Kit.ShieldRing { width: 200; height: 200; theme: skin; levels: [1, 0.5, 0, 0.1] }
        Kit.PadButton { theme: skin; label: "Pad" }
        Kit.Widget { width: 300; height: 200; theme: skin; kind: "media" }
        Kit.WidgetTray { width: 400; height: 200; theme: skin; plugin: page.plugin }
        Kit.Heartbeat { width: 300; height: 150; theme: skin; bpm: 90 }
        Kit.FillIcon { width: 150; height: 200; theme: skin; value: 0.6; shape: "heart" }
        Kit.FillIcon { width: 150; height: 200; theme: skin; value: 0.1; shape: "drop" }
        Kit.FillIcon { width: 150; height: 200; theme: skin; value: 1; shape: "food" }
        Kit.FillIcon { width: 150; height: 200; theme: skin; known: false; shape: "tank" }
        Kit.Thermometer { width: 150; height: 200; theme: skin; value: 37; from: 33; to: 43 }
    }
}
