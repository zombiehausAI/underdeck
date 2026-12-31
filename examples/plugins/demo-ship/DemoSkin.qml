import "qrc:/qml/kit" as Kit

// The plugin's own look, whatever the dashboard's is. The colour is a choice it saves itself.
Kit.Skin {
    property var plugin
    readonly property var colours: ["#ff9f43", "#46d9a8", "#8ab4ff"]
    readonly property int chosen: plugin.settings.colour ?? 0

    background: "#0d0a07"
    ink: "#fdf3e7"
    accent: colours[chosen % colours.length]
    card: Qt.alpha(accent, 0.07)
    corner: 10

    function next() {
        plugin.save("colour", (chosen + 1) % colours.length);
    }
}
