import QtQuick
import QtQuick.Layouts

// Weather and night dimming.
ColumnLayout {
    id: page

    required property Theme theme
    property bool searching: false

    spacing: 12

    Setting {
        visible: !page.searching
        theme: page.theme
        title: "Weather"

        Choice {
            theme: page.theme
            label: weather.place ? "Change town" : "Choose a town"
            onTapped: page.searching = true
        }

        Choice {
            theme: page.theme
            label: weather.fahrenheit ? "°F" : "°C"
            onTapped: weather.fahrenheit = !weather.fahrenheit
        }

        Choice {
            visible: weather.place !== ""
            theme: page.theme
            label: "Remove"
            onTapped: weather.remove()
        }

        Label {
            theme: page.theme
            Layout.fillWidth: true
            text: weather.place ? weather.place + (weather.text ? " · " + weather.text : "") + " · Open-Meteo.com, © OpenStreetMap"
                : "Shown beside the date."
            color: "#a9abb6"
            opacity: 1
            font.pixelSize: 24 * look.textScale
        }
    }

    TownSearch {
        visible: page.searching
        Layout.fillWidth: true
        theme: page.theme
        onDone: page.searching = false
    }

    Setting {
        visible: !page.searching
        theme: page.theme
        title: "Notifications"

        Choice {
            theme: page.theme
            label: notifications.enabled ? "Shown on the dashboard" : "Off"
            on: notifications.enabled
            onTapped: notifications.enabled = !notifications.enabled
        }

        Label {
            theme: page.theme
            Layout.fillWidth: true
            text: "Anyone who can see this screen can read them."
            color: "#a9abb6"
            opacity: 1
            font.pixelSize: 24 * look.textScale
        }
    }

    Setting {
        visible: !page.searching
        theme: page.theme
        title: "Night dimming"

        Repeater {
            model: [["Off", 0], ["Dim", 50], ["Darker", 75], ["Darkest", 92]]

            Choice {
                required property var modelData

                theme: page.theme
                label: modelData[0]
                on: app.dimLevel === modelData[1]
                onTapped: app.dimLevel = modelData[1]
            }
        }
    }

    Repeater {
        model: [["From", "dimFrom"], ["Until", "dimTo"]]

        Setting {
            id: hours

            required property var modelData

            visible: !page.searching && app.dimLevel > 0
            theme: page.theme
            title: modelData[0]

            Choice {
                theme: page.theme
                label: "−"
                onTapped: app[hours.modelData[1]] = (app[hours.modelData[1]] + 23) % 24
            }

            Label {
                theme: page.theme
                text: String(app[hours.modelData[1]]).padStart(2, "0") + ":00"
                color: "#f4f4f6"
                font.pixelSize: 32 * look.textScale
            }

            Choice {
                theme: page.theme
                label: "+"
                onTapped: app[hours.modelData[1]] = (app[hours.modelData[1]] + 1) % 24
            }
        }
    }

    Item { Layout.fillHeight: true }
}
