import QtQuick

// The whole list: tap a line to tick it off.
Rectangle {
    id: list

    required property Theme theme

    visible: false
    color: "#0b0c12"

    MouseArea { anchors.fill: parent }

    Label {
        x: 24
        y: 40
        theme: list.theme
        text: "To do"
        color: "#f4f4f6"
        opacity: 1
        font.pixelSize: 36
    }

    Row {
        anchors.right: parent.right
        anchors.rightMargin: 24
        y: 24
        spacing: 12

        Choice {
            theme: list.theme
            label: "Add"
            onTapped: {
                calendar.openingWindow(); // the same move to the main screen
                adding.show();
            }
        }

        Choice {
            theme: list.theme
            label: "Clear ticked"
            onTapped: todos.clearDone()
        }

        Choice {
            theme: list.theme
            label: "Close"
            onTapped: list.visible = false
        }
    }

    ListView {
        anchors.fill: parent
        anchors.margins: 24
        anchors.topMargin: 120
        spacing: 10
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        model: todos.items

        delegate: Rectangle {
            id: card

            required property var modelData
            required property int index

            width: ListView.view.width
            height: 80
            radius: 18
            color: "#1b1d26"
            opacity: tap.pressed ? 0.7 : 1

            Text {
                anchors.fill: parent
                anchors.leftMargin: 24
                anchors.rightMargin: 24
                verticalAlignment: Text.AlignVCenter
                text: (card.modelData.done ? "✓   " : "○   ") + card.modelData.text
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: card.modelData.done ? "#6b6e7a" : "#f4f4f6"
                font.family: list.theme.font
                font.pixelSize: 30
                font.strikeout: card.modelData.done
            }

            MouseArea {
                id: tap

                anchors.fill: parent
                onClicked: todos.toggle(card.index)
            }
        }
    }

    AskText {
        id: adding

        theme: list.theme
        question: "What needs doing?"
        complaint: "Type something first (or the list is full)."
        accept: text => todos.add(text)
    }
}
