import QtQuick

// A panel over the dashboard for typing or pasting. While one is open the dashboard may have
// the keyboard. An ordinary window would open underneath the dashboard, where no one sees it.
Rectangle {
    id: sheet

    required property Theme theme
    property string title: ""
    default property alias content: body.data
    property bool holding: false
    // The box being typed into, if it is one of this panel's.
    readonly property Item box: {
        const item = Window.activeFocusItem;
        for (let up = item; up; up = up.parent) {
            if (up === body)
                return typeof item.insert === "function" ? item : null;
        }
        return null;
    }
    readonly property bool keys: visible && typing.keys !== false
    readonly property real keysHeight: !keys ? 0 : width >= height ? Math.min(374, height * 0.52) : 520
    // Brings the box being typed into back above the keyboard.
    function reveal() {
        if (!box)
            return;
        const at = box.mapToItem(body, 0, 0).y;
        const most = Math.max(0, flick.contentHeight - flick.height);
        if (at < flick.contentY || at + box.height > flick.contentY + flick.height)
            flick.contentY = Math.max(0, Math.min(most, at - 20));
    }
    onBoxChanged: Qt.callLater(reveal)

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
        if (visible) {
            raise();
            if (typeof keyLabels !== "undefined" && keyLabels.listen)
                keyLabels.listen();
        } else {
            board.reset();
        }
        hold(visible);
    }
    Component.onDestruction: hold(false)

    MouseArea { anchors.fill: parent }

    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 12
        width: Math.min(1100, parent.width - 32)
        height: Math.min(body.childrenRect.height + 100, parent.height - 24 - sheet.keysHeight)
        radius: 24
        color: "#181a20"
        border.width: 2
        border.color: "#3a3e4c"

        Text {
            x: 32
            y: 20
            width: parent.width - 64 - toggle.width
            textFormat: Text.PlainText
            elide: Text.ElideRight
            text: sheet.title
            color: "#f4f4f6"
            font.pixelSize: 30 * look.textScale
            font.weight: Font.Bold
        }

        Choice {
            id: toggle

            anchors.right: parent.right
            anchors.rightMargin: 16
            y: 8
            implicitHeight: 60
            theme: sheet.theme
            label: sheet.keys ? "Hide keyboard" : "Keyboard"
            onTapped: typing.keys = !sheet.keys
        }

        Flickable {
            id: flick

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

    TypeInto {
        id: typist

        input: sheet.box
        onDismissed: sheet.close()
    }

    KeyBoard {
        id: board

        theme: sheet.theme
        target: typist
        compact: true
        visible: sheet.keys
        x: 12
        width: sheet.width - 24
        height: Math.max(0, sheet.keysHeight - 12)
        y: sheet.height - height - 12
    }
}
