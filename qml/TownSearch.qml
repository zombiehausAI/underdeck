import QtQuick
import QtQuick.Layouts

// Keys to tap a town's name or postal code with: the dashboard never takes the real keyboard.
GridLayout {
    id: search

    required property Theme theme
    property string typed: ""
    readonly property bool narrow: width < 1400
    // Twelve and a half keys and their gaps make the widest row.
    readonly property real key: Math.min(84, ((narrow ? width : 1160) - 80) / 12.5)
    signal done()

    function press(value) {
        if (value === "Delete")
            typed = typed.slice(0, -1);
        else if (value === "Space")
            typed += " ";
        else
            typed += typed === "" || typed.endsWith(" ") ? value : value.toLowerCase();
    }

    columns: narrow ? 1 : 2
    columnSpacing: 24
    rowSpacing: 10

    Column {
        Layout.alignment: Qt.AlignTop
        spacing: 8

        Row {
            spacing: 12

            Label {
                theme: search.theme
                anchors.verticalCenter: parent.verticalCenter
                width: search.key * 7
                text: search.typed || "Town, or town, country"
                color: "#f4f4f6"
                opacity: search.typed ? 1 : 0.5
                font.pixelSize: 30 * look.textScale
            }

            Choice {
                theme: search.theme
                label: "Search"
                on: true
                onTapped: weather.search(search.typed)
            }

            Choice {
                theme: search.theme
                label: "Cancel"
                onTapped: search.done()
            }
        }

        Repeater {
            model: ["1234567890", "QWERTYUIOP", "ASDFGHJKL-'", "ZXCVBNM.,"]

            Row {
                id: keys

                required property string modelData
                required property int index

                spacing: 8

                Repeater {
                    model: keys.modelData.split("").concat(keys.index === 3 ? ["Space", "Delete"] : [])

                    Choice {
                        required property string modelData

                        theme: search.theme
                        implicitWidth: modelData.length > 1 ? search.key * 1.75 : search.key
                        label: modelData
                        onTapped: search.press(modelData)
                    }
                }
            }
        }
    }

    ColumnLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true

        Label {
            theme: search.theme
            Layout.fillWidth: true
            visible: text !== ""
            text: weather.status
            wrapMode: Text.WordWrap
            color: "#a9abb6"
            opacity: 1
            font.pixelSize: 24 * look.textScale
        }

        // Scrolls: a common name has many matches.
        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 320
            spacing: 8
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: weather.found

            delegate: Choice {
                required property string modelData
                required property int index

                theme: search.theme
                width: ListView.view.width
                label: modelData
                onTapped: {
                    weather.choose(index);
                    search.done();
                }
            }
        }
    }
}
