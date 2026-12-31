import QtQuick

// A keyboard and a touchpad for the computer. The dashboard never takes the keyboard itself, so
// what is typed here goes to whichever program has it.
Rectangle {
    id: view

    required property Theme theme
    readonly property bool wide: width >= height * 2 // the touchpad beside the keys
    readonly property real side: wide ? 680 : width - 24

    function open() {
        visible = true;
        keyLabels.listen();
        remote.open();
    }

    visible: false
    color: "#0b0c12"
    onVisibleChanged: {
        if (!visible) {
            board.reset();
            remote.close();
        }
    }

    MouseArea { anchors.fill: parent }

    KeyBoard {
        id: board

        theme: view.theme
        enabled: remote.state === "ready"
        opacity: enabled ? 1 : 0.3
        x: 12
        y: view.wide ? 12 : view.height - height - 12
        width: view.wide ? view.width - view.side - 36 : view.side
        height: view.wide ? view.height - 24 : Math.min(840, view.height * 0.52)
    }

    Item {
        x: view.wide ? view.width - view.side - 12 : 12
        y: 12
        width: view.side
        height: view.wide ? view.height - 24 : view.height - board.height - 36

        TouchPad {
            id: pad

            theme: view.theme
            enabled: remote.state === "ready"
            opacity: enabled ? 1 : 0.3
            width: parent.width
            anchors.top: close.bottom
            anchors.topMargin: 12
            anchors.bottom: buttons.top
            anchors.bottomMargin: 8
        }

        Choice {
            id: close

            theme: view.theme
            anchors.right: parent.right
            label: "Close"
            onTapped: view.visible = false
        }

        Label {
            theme: view.theme
            anchors.left: parent.left
            anchors.verticalCenter: close.verticalCenter
            text: "Keyboard and touchpad"
            color: "#f4f4f6"
            opacity: 1
            font.pixelSize: 30 * look.textScale
        }

        Row {
            id: buttons

            anchors.bottom: parent.bottom
            spacing: 8
            enabled: pad.enabled
            opacity: pad.opacity

            Repeater {
                model: [[0x110, "Left"], [0x112, "Middle"], [0x111, "Right"]]

                KeyCap {
                    required property var modelData

                    theme: view.theme
                    width: (view.side - 16) / 3
                    height: 96
                    label: modelData[1]
                    onPressed: remote.button(modelData[0], true)
                    onReleased: remote.button(modelData[0], false)
                }
            }
        }
    }

    Rectangle {
        anchors.centerIn: parent
        visible: remote.state !== "ready"
        width: message.implicitWidth + 64
        height: message.implicitHeight + 48
        radius: view.theme.corner * 0.6
        color: view.theme.sheet

        Column {
            id: message

            anchors.centerIn: parent
            spacing: 20

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(implicitWidth, view.width - 100)
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
                text: ({ asking: "Your desktop is asking whether to allow this. Answer it there.",
                         refused: "It was not allowed.",
                         unavailable: "This desktop does not let an app type and point." })[remote.state]
                      ?? "Not connected."
                color: "#f4f4f6"
                font.family: view.theme.font
                font.pixelSize: 28 * look.textScale
            }

            Choice {
                theme: view.theme
                anchors.horizontalCenter: parent.horizontalCenter
                visible: remote.state === "refused" || remote.state === "idle"
                label: "Ask again"
                onTapped: remote.open()
            }
        }
    }
}
