import QtQuick
import "qrc:/qml/kit" as Kit

// On foot there is little to fly, so this page gives the user's widgets most of the screen.
Item {
    id: page

    property var plugin
    property var theme // the user's look; this plugin uses its own, below
    readonly property DemoSkin skin: DemoSkin { plugin: page.plugin }
    readonly property bool ownExit: true

    Rectangle {
        anchors.fill: parent
        color: page.skin.background
    }

    Row {
        id: header

        x: 16
        y: 16
        spacing: 24

        Kit.ExitButton { theme: page.skin }
        Kit.PageTabs { theme: page.skin; plugin: page.plugin }
        Kit.PadButton {
            implicitHeight: 72
            theme: page.skin
            label: "Colour"
            onTapped: page.skin.next()
        }
    }

    Kit.WidgetTray {
        id: tray

        theme: page.skin
        plugin: page.plugin
        x: 16
        y: header.y + header.height + 16
        width: page.width - 32
        height: page.height - y - actions.height - 32
    }

    Row {
        id: actions

        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 16
        spacing: 24

        Kit.PadButton {
            width: 300
            theme: page.skin
            label: "Take the pilot's seat"
            onTapped: page.plugin.action("seat")
        }

        Kit.PadButton {
            width: 300
            theme: page.skin
            label: "Call a refuel"
            onTapped: page.plugin.action("refuel")
        }
    }
}
