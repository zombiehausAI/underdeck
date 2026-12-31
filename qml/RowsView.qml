import QtQuick

// All of a RowsTile's lines.
Rectangle {
    id: view

    required property Theme theme
    property var source: null
    property string title: ""
    property string empty: ""

    function open(from, heading, nothing) {
        source = from;
        title = heading;
        empty = nothing;
        from.watch(true);
        visible = true;
    }

    function close() {
        source.watch(false);
        visible = false;
    }

    visible: false
    color: "#0b0c12"

    MouseArea { anchors.fill: parent }

    Label {
        x: 24
        y: 40
        theme: view.theme
        text: view.title
        color: "#f4f4f6"
        opacity: 1
        font.pixelSize: 36 * look.textScale
    }

    Choice {
        anchors.right: parent.right
        anchors.rightMargin: 24
        y: 24
        theme: view.theme
        label: "Close"
        onTapped: view.close()
    }

    Label {
        anchors.centerIn: parent
        visible: list.count === 0
        theme: view.theme
        text: view.empty
        color: "#a9abb6"
        opacity: 1
        font.pixelSize: 28 * look.textScale
    }

    ListView {
        id: list

        anchors.fill: parent
        anchors.margins: 24
        anchors.topMargin: 120
        spacing: 10
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        model: view.source?.rows ?? []

        delegate: Rectangle {
            id: card

            required property var modelData

            width: ListView.view.width
            height: 96
            radius: 18
            color: "#1b1d26"
            border.width: modelData.current ? 3 : 0
            border.color: view.theme.accent

            // A drive can be tapped to put it on the Disk card and at the head of this list.
            MouseArea {
                anchors.fill: parent
                enabled: card.modelData.mount !== undefined
                onClicked: {
                    monitor.chooseDisk(card.modelData.mount);
                    drives.refresh();
                }
            }

            Text {
                x: 24
                y: 14
                width: parent.width * 0.5
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: card.modelData.title
                color: "#f4f4f6"
                font.family: view.theme.font
                font.pixelSize: 28 * look.textScale
            }

            Text {
                anchors.right: parent.right
                anchors.rightMargin: 24
                y: 20
                textFormat: Text.PlainText
                text: card.modelData.detail
                color: "#a9abb6"
                font.family: view.theme.font
                font.pixelSize: 22 * look.textScale
            }

            Rectangle {
                x: 24
                y: 70
                width: parent.width - 48
                height: 10
                radius: 5
                color: "#2a2d37"

                Rectangle {
                    width: parent.width * Math.min(1, card.modelData.share)
                    height: parent.height
                    radius: 5
                    color: view.theme.accent
                }
            }
        }
    }
}
