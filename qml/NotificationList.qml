import QtQuick

// Every notification since Underdeck started, newest first.
Rectangle {
    id: list

    required property Theme theme

    visible: false
    color: "#0b0c12"

    MouseArea { anchors.fill: parent }

    Row {
        anchors.right: parent.right
        anchors.rightMargin: 24
        y: 24
        spacing: 12

        Choice {
            theme: list.theme
            label: "Clear"
            onTapped: notifications.clear()
        }

        Choice {
            theme: list.theme
            label: "Close"
            onTapped: list.visible = false
        }
    }

    Label {
        x: 24
        y: 40
        theme: list.theme
        text: "Notifications"
        color: "#f4f4f6"
        opacity: 1
        font.pixelSize: 36 * look.textScale
    }

    ListView {
        anchors.fill: parent
        anchors.margins: 24
        anchors.topMargin: 120
        spacing: 12
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        model: notifications.items

        delegate: Rectangle {
            id: card

            required property var modelData

            width: ListView.view.width
            height: words.height + 28
            radius: 18
            color: "#1b1d26"

            NotificationRow {
                id: words

                x: 24
                y: 14
                width: parent.width - 48
                theme: list.theme
                item: card.modelData
                ink: "#f4f4f6"
                size: 28
                lines: 3
            }
        }
    }
}
