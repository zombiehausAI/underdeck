import QtQuick
import "qrc:/qml/kit" as Kit

// A page is given "plugin" and "theme", like a widget, and fills the space it gets.
Item {
    id: page

    property var plugin
    property var theme // the user's look; this plugin uses its own, below
    readonly property DemoSkin skin: DemoSkin { plugin: page.plugin }
    readonly property var ship: plugin.values.flight ?? { speed: 0, throttle: 0, fuel: 0, heat: 0, shields: [0, 0, 0, 0] }
    readonly property bool wide: width >= height
    readonly property bool ownExit: true // it places its own way out, below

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

    // The user's widgets: down the side when lying flat, along the bottom when upright.
    Kit.WidgetTray {
        id: tray

        theme: page.skin
        plugin: page.plugin
        visible: page.plugin.widgets.length > 0
        width: page.wide ? (visible ? 520 : 0) : page.width - 32
        height: page.wide ? page.height - 32 : (visible ? 560 : 0)
        x: page.wide ? page.width - (visible ? width + 16 : 0) : 16
        y: page.height - height - (visible ? 16 : 0)
    }

    Grid {
        x: 16
        y: header.y + header.height + 16
        width: (page.wide ? tray.x : page.width) - 32
        height: (page.wide ? page.height : tray.y) - y - 16
        columns: page.wide ? 3 : 1
        spacing: 16

        readonly property real cellWidth: (width - spacing * (columns - 1)) / columns
        readonly property real cellHeight: page.wide ? height : (height - spacing * 2) / 3

        Kit.Frame {
            width: parent.cellWidth
            height: parent.cellHeight
            theme: page.skin
            title: "Drive"

            Kit.Gauge {
                width: parent.width
                height: parent.height - 84
                theme: page.skin
                label: "Speed"
                unit: "m/s"
                to: 600
                value: page.ship.speed
            }

            Kit.SegmentBar {
                anchors.bottom: parent.bottom
                width: parent.width
                theme: page.skin
                label: "Throttle"
                value: page.ship.throttle / 100
            }
        }

        Kit.Frame {
            width: parent.cellWidth
            height: parent.cellHeight
            theme: page.skin
            title: "Defence"

            Kit.ShieldRing {
                width: parent.width
                height: parent.height - 84
                theme: page.skin
                levels: page.ship.shields
            }

            Kit.SegmentBar {
                anchors.bottom: parent.bottom
                width: parent.width
                theme: page.skin
                label: "Fuel"
                value: page.ship.fuel
                warnBelow: 0.2
            }
        }

        Kit.Frame {
            width: parent.cellWidth
            height: parent.cellHeight
            theme: page.skin
            title: "Systems"

            Kit.Gauge {
                width: parent.width
                height: parent.height - 204
                theme: page.skin
                label: "Heat"
                unit: "%"
                value: page.ship.heat
                warnAt: 70
                dangerAt: 85
            }

            Grid {
                id: pads

                anchors.bottom: parent.bottom
                width: parent.width
                columns: 2
                spacing: 12

                Kit.PadButton {
                    width: (pads.width - 12) / 2
                    theme: page.skin
                    label: "Boost"
                    active: page.ship.boost === true
                    onTapped: page.plugin.action("boost")
                }

                Kit.PadButton {
                    width: (pads.width - 12) / 2
                    theme: page.skin
                    label: "Vent heat"
                    onTapped: page.plugin.action("vent")
                }

                Kit.PadButton {
                    width: (pads.width - 12) / 2
                    theme: page.skin
                    label: "Leave seat"
                    onTapped: page.plugin.action("seat")
                }

                Kit.PadButton {
                    width: (pads.width - 12) / 2
                    theme: page.skin
                    label: "Hold to eject"
                    danger: true
                    holdSeconds: 1.2
                    onTapped: page.plugin.action("eject")
                }
            }
        }
    }
}
