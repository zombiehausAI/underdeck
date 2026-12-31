import QtQuick
import QtQuick.Window

// Writing notes, in an ordinary window on the main screen. They are kept as they are typed.
Window {
    id: pad

    required property Theme theme

    title: "Underdeck notes"
    width: 720
    height: 540
    color: "#181a20"
    onVisibleChanged: {
        if (visible) {
            editor.text = notes.text;
            editor.forceActiveFocus();
        }
    }

    Flickable {
        id: scroll

        anchors.fill: parent
        anchors.margins: 24
        anchors.bottomMargin: 112
        contentHeight: editor.height
        clip: true

        TextEdit {
            id: editor

            width: scroll.width
            height: Math.max(implicitHeight, scroll.height)
            color: "#f4f4f6"
            font.pixelSize: 18
            textFormat: TextEdit.PlainText
            wrapMode: TextEdit.Wrap
            selectByMouse: true
            onTextChanged: if (pad.visible) notes.text = text
            onCursorRectangleChanged: {
                if (cursorRectangle.y < scroll.contentY)
                    scroll.contentY = cursorRectangle.y;
                else if (cursorRectangle.y + cursorRectangle.height > scroll.contentY + scroll.height)
                    scroll.contentY = cursorRectangle.y + cursorRectangle.height - scroll.height;
            }
        }
    }

    Choice {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 24
        theme: pad.theme
        label: "Done"
        on: true
        onTapped: pad.close()
    }
}
