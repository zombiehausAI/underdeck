import QtQuick

// A titled panel of rows, each with what can be done to it under it. Anything named in
// "careful" takes two taps.
Rectangle {
    id: panel

    required property Theme theme
    property string title: ""
    property string empty: ""
    property var buttons: [] // beside the title
    property var rows: []    // each: name, detail, share (0 to 1, optional), actions
    property var careful: []
    property string armed: ""
    signal pressed(string label)
    signal picked(int row, string action)

    radius: 18
    color: "#14161f"
    clip: true

    Timer {
        id: doubt

        interval: 3000
        onTriggered: panel.armed = ""
    }

    function tap(key, label, go) {
        if (careful.indexOf(label) >= 0 && armed !== key) {
            armed = key;
            doubt.restart();
            return;
        }
        armed = "";
        go();
    }

    component Small: Rectangle {
        property string key: ""
        property string label: ""
        signal tapped()

        width: Math.max(84, words.implicitWidth + 32)
        height: 56
        radius: 14
        color: panel.armed === key ? panel.theme.danger : "#2a2d37"
        scale: area.pressed ? 0.93 : 1

        Text {
            id: words

            anchors.centerIn: parent
            text: panel.armed === parent.key ? "Sure?" : parent.label
            textFormat: Text.PlainText
            color: "#f4f4f6"
            font.family: panel.theme.font
            font.pixelSize: 21 * look.textScale
        }

        MouseArea {
            id: area

            anchors.fill: parent
            onClicked: parent.tapped()
        }
    }

    Column {
        id: head

        x: 16
        y: 12
        width: parent.width - 32
        spacing: 10

        Label {
            theme: panel.theme
            width: parent.width
            text: panel.title
            color: "#f4f4f6"
            opacity: 1
            font.pixelSize: 28 * look.textScale
            font.weight: Font.Bold
        }

        Flow {
            width: parent.width
            spacing: 8
            visible: panel.buttons.length > 0

            Repeater {
                model: panel.buttons

                Small {
                    required property string modelData

                    key: "head " + modelData
                    label: modelData
                    onTapped: panel.tap(key, label, () => panel.pressed(label))
                }
            }
        }
    }

    Label {
        theme: panel.theme
        anchors.centerIn: parent
        width: parent.width - 32
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        visible: list.count === 0
        text: panel.empty
        color: "#777a85"
        opacity: 1
        font.pixelSize: 22 * look.textScale
    }

    ListView {
        id: list

        x: 16
        y: head.y + head.height + 12
        width: parent.width - 32
        height: parent.height - y - 12
        clip: true
        spacing: 10
        boundsBehavior: Flickable.StopAtBounds
        model: panel.rows.length

        delegate: Rectangle {
            id: row

            required property int index
            readonly property var one: panel.rows[index] ?? ({})

            width: list.width
            height: inside.height + 20
            radius: 14
            color: "#1b1d26"

            Rectangle {
                width: parent.width * (row.one.share ?? 0)
                height: parent.height
                radius: parent.radius
                color: panel.theme.accent
                opacity: 0.25
            }

            Column {
                id: inside

                x: 14
                y: 10
                width: parent.width - 28
                spacing: 8

                Text {
                    width: parent.width
                    text: row.one.name ?? ""
                    textFormat: Text.PlainText // much of this is written by strangers
                    wrapMode: Text.Wrap
                    color: "#f4f4f6"
                    font.family: panel.theme.font
                    font.pixelSize: 23 * look.textScale
                }

                Text {
                    width: parent.width
                    visible: text !== ""
                    text: row.one.detail ?? ""
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                    color: "#a9abb6"
                    font.family: panel.theme.font
                    font.pixelSize: 20 * look.textScale
                }

                Flow {
                    width: parent.width
                    spacing: 8
                    visible: actions.count > 0

                    Repeater {
                        id: actions

                        model: row.one.actions ?? []

                        Small {
                            required property string modelData

                            key: row.index + " " + modelData
                            label: modelData
                            onTapped: panel.tap(key, label, () => panel.picked(row.index, label))
                        }
                    }
                }
            }
        }
    }
}
