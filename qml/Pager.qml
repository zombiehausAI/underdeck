import QtQuick

// One dot for each page of tiles; tap one to go there.
Row {
    id: pager

    required property Theme theme
    required property int count
    required property int current
    signal picked(int index)

    Repeater {
        model: pager.count

        Item {
            required property int index

            width: 96
            height: pager.height

            Rectangle {
                anchors.centerIn: parent
                width: parent.index === pager.current ? 40 : 16
                height: 16
                radius: 8
                color: parent.index === pager.current ? pager.theme.accent : pager.theme.ink
                opacity: parent.index === pager.current ? 1 : 0.4

                Behavior on width { NumberAnimation { duration: 140 } }
            }

            MouseArea {
                anchors.fill: parent
                onClicked: pager.picked(parent.index)
            }
        }
    }
}
