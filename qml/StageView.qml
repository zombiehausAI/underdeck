import QtQuick

// A plugin's page over the whole screen. The page decides what goes where; all that is kept
// back is a way out, for a page that draws none of its own.
Rectangle {
    id: view

    required property Theme theme

    readonly property var plugin: pluginScreen.plugin
    readonly property var current: plugin ? plugin.pages.find(page => page.id === pluginScreen.page) ?? null : null
    // Through a string, so a page is rebuilt only when it really changes.
    readonly property string source: current ? current.file.toString() : ""
    readonly property bool failed: plugin !== null && (plugin.error !== "" || loader.status === Loader.Error)

    // A page that draws the alerts itself, from pluginScreen.alerts, says so.
    readonly property bool ownAlerts: !failed && loader.item !== null && loader.item.ownAlerts === true

    color: theme.background

    // Nothing behind may be touched.
    MouseArea { anchors.fill: parent }

    Loader {
        id: loader

        anchors.fill: parent
        clip: true

        function load() {
            if (view.source === "")
                setSource("");
            else
                setSource(view.source, { plugin: view.plugin, theme: view.theme });
        }

        Component.onCompleted: load()
    }

    onSourceChanged: loader.load()

    Label {
        theme: view.theme
        anchors.centerIn: parent
        visible: view.failed
        text: view.plugin ? view.plugin.name + ": " + (view.plugin.error || "this page has an error.") : ""
        font.pixelSize: 28 * look.textScale
    }

    Btn {
        x: 8
        y: 8
        visible: view.failed || !(loader.item && loader.item.ownExit === true)
        theme: view.theme
        fixed: true
        implicitWidth: 72
        implicitHeight: 72
        color: "#cc181a20"
        ink: "#f4f4f6"
        icon: "M15 5l-7 7 7 7 1.5-1.5L11 12l5.5-5.5z"
        onTapped: pluginScreen.close()
    }
}
