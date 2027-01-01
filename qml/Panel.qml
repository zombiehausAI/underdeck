import QtQuick
import QtQuick.Layouts

// The Customise panel. It keeps its own colours so that no look can make it unusable.
Rectangle {
    id: panel

    required property Theme theme
    required property string prefix
    property string page: "Style"
    signal arrange()

    visible: false
    color: "#181a20"

    MouseArea { anchors.fill: parent }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 16

        Flow {
            Layout.fillWidth: true
            spacing: 7

            Repeater {
                model: ["Style", "Background", "Colours", "Transparency", "Fonts", "Panels", "Looks", "Plugins", "Extras", "Sensors", "App"]

                Choice {
                    required property string modelData

                    theme: panel.theme
                    implicitWidth: contentWidth + 41 // narrower, so the tabs fit one row
                    label: modelData
                    on: panel.page === modelData
                    onTapped: panel.page = modelData

                    // A dot when a plugin has an update waiting; it takes no room in the row.
                    Rectangle {
                        anchors.right: parent.right
                        width: 16
                        height: 16
                        radius: 8
                        color: "#4a6fd6"
                        visible: parent.modelData === "Plugins" && Object.keys(pluginChecker.available).length > 0
                    }
                }
            }

            Choice {
                theme: panel.theme
                label: "Done"
                color: "#4a6fd6"
                onTapped: panel.visible = false
            }
        }

        Loader {
            id: loader

            Layout.fillWidth: true
            Layout.fillHeight: true
            sourceComponent: ({ Style: style, Background: background, Colours: colours, Transparency: transparency,
                                Fonts: fonts, Panels: panels, Looks: looks, Plugins: pluginPage, Extras: extras,
                                Sensors: sensorPage, App: application })[panel.page]
        }
    }

    Component { id: style; PageStyle { theme: panel.theme } }
    Component { id: background; PageBackground { theme: panel.theme } }
    Component { id: colours; PageColours { theme: panel.theme } }
    Component { id: transparency; PageTransparency { theme: panel.theme } }
    Component { id: fonts; PageFonts { theme: panel.theme } }
    Component { id: panels; PagePanels { theme: panel.theme; prefix: panel.prefix; onArrange: panel.arrange() } }
    Component { id: looks; PageLooks { theme: panel.theme } }
    Component { id: extras; PageExtras { theme: panel.theme } }
    Component { id: sensorPage; PageSensors { theme: panel.theme } }
    Component { id: application; PageApp { theme: panel.theme } }
    Component { id: pluginPage; PagePlugins { theme: panel.theme } }
}
