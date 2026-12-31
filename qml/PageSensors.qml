import QtQuick
import QtQuick.Layouts

// Which graphics card and drive to show, and names for the fans.
ColumnLayout {
    id: page

    required property Theme theme

    spacing: 20

    Setting {
        theme: page.theme
        title: "Graphics card"

        Repeater {
            model: monitor.cards

            Choice {
                required property var modelData

                theme: page.theme
                label: modelData.label
                on: modelData.current
                onTapped: monitor.chooseCard(modelData.key)
            }
        }

        Label {
            theme: page.theme
            visible: monitor.cards.length === 0
            text: "None that can be read."
            color: "#a9abb6"
            opacity: 1
            font.pixelSize: 24 * look.textScale
        }
    }

    Setting {
        theme: page.theme
        title: "Disk card shows"

        Flow {
            Layout.fillWidth: true
            spacing: 12

            Repeater {
                // By count, so that the buttons stay put while the figures change.
                model: monitor.disks.length

                Choice {
                    required property int index
                    readonly property var disk: monitor.disks[index] ?? ({ key: "", label: "", current: false })

                    theme: page.theme
                    label: disk.label
                    on: disk.current
                    onTapped: {
                        monitor.chooseDisk(disk.key);
                        drives.refresh();
                    }
                }
            }
        }
    }

    Setting {
        theme: page.theme
        title: "Fans"

        Label {
            theme: page.theme
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            text: monitor.fans.length ? "Tap a fan to name it. To find out which is which, watch the figures change."
                : "No fans are reported. The motherboard may need its sensor driver loaded."
            color: "#a9abb6"
            opacity: 1
            font.pixelSize: 24 * look.textScale
        }
    }

    Flow {
        Layout.fillWidth: true
        spacing: 12

        Repeater {
            // By count, so that the buttons stay put while the speeds change.
            model: monitor.fans.length

            Choice {
                required property int index
                readonly property var fan: monitor.fans[index] ?? ({ key: "", name: "", rpm: 0 })

                theme: page.theme
                label: fan.name + " · " + Math.round(fan.rpm) + " rpm"
                onTapped: {
                    naming.key = fan.key;
                    naming.show();
                }
            }
        }
    }

    Item { Layout.fillHeight: true }

    // In an Item of its own: the sheet lays itself out, which a layout would not allow.
    Item {
        Layout.preferredHeight: 0

        AskSheet {
            id: naming
            title: "Fan name"

            property string key: ""

            theme: page.theme
            question: "A name for this fan (leave empty for its own):"
            accept: text => {
                monitor.renameFan(key, text);
                return true;
            }
        }
    }
}
