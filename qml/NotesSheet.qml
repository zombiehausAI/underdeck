import QtQuick

// Writing notes. They are kept as they are typed.
Sheet {
    id: pad

    title: "Notes"
    onVisibleChanged: {
        if (visible) {
            editor.text = notes.text;
            editor.forceActiveFocus();
        }
    }

    Column {
        width: parent.width
        spacing: 16

        Rectangle {
            width: parent.width
            height: 440
            radius: 14
            color: "#2a2d37"

            Flickable {
                id: scroll

                anchors.fill: parent
                anchors.margins: 20
                contentHeight: editor.height
                clip: true

                TextEdit {
                    id: editor

                    width: scroll.width
                    height: Math.max(implicitHeight, scroll.height)
                    color: "#f4f4f6"
                    font.pixelSize: 26 * look.textScale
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
        }

        Row {
            anchors.right: parent.right
            spacing: 12

            Choice {
                theme: pad.theme
                label: "Paste"
                onTapped: {
                    editor.forceActiveFocus();
                    editor.paste();
                }
            }

            Choice {
                theme: pad.theme
                label: "Done"
                on: true
                onTapped: pad.close()
            }
        }
    }
}
