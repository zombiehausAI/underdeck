import QtQuick

// A whole pad: every button, large. In editing, a tap changes a button and does not press it.
Rectangle {
    id: view

    required property Theme theme
    property int pad: 0
    property bool editing: false
    readonly property var buttons: pads.all[pad]

    function open(which) {
        pad = which;
        editing = pads.all[which].length === 0;
        visible = true;
    }

    visible: false
    color: "#0b0c12"

    MouseArea { anchors.fill: parent }

    Label {
        x: 24
        y: 40
        theme: view.theme
        text: view.editing ? "Tap a button to change it" : "Shortcuts"
        color: "#f4f4f6"
        opacity: 1
        font.pixelSize: 36 * look.textScale
    }

    Row {
        anchors.right: parent.right
        anchors.rightMargin: 24
        y: 24
        spacing: 12

        Choice {
            theme: view.theme
            label: "Add"
            visible: view.buttons.length < 24
            onTapped: editor.edit(view.pad, -1)
        }

        Choice {
            theme: view.theme
            label: "Edit"
            on: view.editing
            visible: view.buttons.length > 0
            onTapped: view.editing = !view.editing
        }

        Choice {
            theme: view.theme
            label: "Close"
            onTapped: view.visible = false
        }
    }

    GridView {
        id: grid

        readonly property int across: Math.max(1, Math.floor(width / 280))

        anchors.fill: parent
        anchors.margins: 18
        anchors.topMargin: 120
        cellWidth: width / across
        cellHeight: 140
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        model: view.buttons.length

        delegate: Item {
            id: cell

            required property int index

            width: grid.cellWidth
            height: grid.cellHeight

            ShortcutKey {
                anchors.fill: parent
                anchors.margins: 6
                theme: view.theme
                button: view.buttons[cell.index] ?? ({})
                border.width: view.editing ? 2 : 0
                border.color: "#f4f4f6"
                onTapped: view.editing ? editor.edit(view.pad, cell.index) : pads.press(view.pad, cell.index)
                onHeld: editor.edit(view.pad, cell.index)
            }
        }
    }

    ShortcutEditor {
        id: editor

        theme: view.theme
    }
}
