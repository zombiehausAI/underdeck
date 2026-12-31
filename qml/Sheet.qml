import QtQuick

// A panel over the dashboard for typing or pasting. While one is open the dashboard may have
// the keyboard. An ordinary window would open underneath the dashboard, where no one sees it.
Rectangle {
    id: sheet

    required property Theme theme
    property string title: ""
    default property alias content: body.data
    property bool holding: false

    function show() {
        visible = true;
    }

    function close() {
        visible = false;
    }

    // Over everything, wherever in the dashboard it was declared.
    function raise() {
        let host = parent;
        while (host && host.objectName !== "sheets")
            host = host.parent;
        if (host)
            parent = host;
    }

    function hold(wanted) {
        if (wanted !== holding) {
            holding = wanted;
            wanted ? typing.hold() : typing.release();
        }
    }

    visible: false
    anchors.fill: parent
    z: 100
    color: "#b3000000"
    onVisibleChanged: {
        if (visible)
            raise();
        hold(visible);
    }
    Component.onDestruction: hold(false)

    MouseArea { anchors.fill: parent }

    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 16
        width: Math.min(1100, parent.width - 32)
        height: Math.min(body.childrenRect.height + 100, parent.height - 32)
        radius: 24
        color: "#181a20"
        border.width: 2
        border.color: "#3a3e4c"

        Text {
            x: 32
            y: 20
            width: parent.width - 64
            textFormat: Text.PlainText
            elide: Text.ElideRight
            text: sheet.title
            color: "#f4f4f6"
            font.pixelSize: 30 * look.textScale
            font.weight: Font.Bold
        }

        Flickable {
            x: 32
            y: 76
            width: parent.width - 64
            height: parent.height - 92
            contentHeight: body.childrenRect.height
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            Item {
                id: body

                width: parent.width
                height: childrenRect.height
            }
        }
    }
}
