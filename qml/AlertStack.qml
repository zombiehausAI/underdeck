import QtQuick

// Plugins' warnings, over whatever is showing. A tap puts one away.
Column {
    id: stack

    required property Theme theme

    spacing: 10

    Repeater {
        model: pluginScreen.alerts

        Rectangle {
            id: card

            required property var modelData
            readonly property color tone: modelData.level === "critical" ? "#ff4d5e"
                : modelData.level === "warning" ? "#ffb020" : "#5cb8ff"

            width: stack.width
            height: words.height + 28
            radius: 14
            color: "#f2161820"
            border.width: 3
            border.color: tone

            Rectangle {
                anchors.fill: parent
                radius: parent.radius
                color: card.tone
                opacity: 0.1

                SequentialAnimation on opacity {
                    running: card.modelData.level === "critical"
                    loops: Animation.Infinite
                    NumberAnimation { to: 0.45; duration: 450; easing.type: Easing.InOutSine }
                    NumberAnimation { to: 0.1; duration: 450; easing.type: Easing.InOutSine }
                }
            }

            Column {
                id: words

                x: 24
                y: 14
                width: parent.width - 48

                Text {
                    width: parent.width
                    textFormat: Text.PlainText // a game or a plugin wrote this
                    elide: Text.ElideRight
                    text: card.modelData.title
                    color: card.tone
                    font.family: stack.theme.font
                    font.pixelSize: 34 * look.textScale
                    font.weight: Font.Bold
                }

                Text {
                    width: parent.width
                    visible: text !== ""
                    textFormat: Text.PlainText
                    wrapMode: Text.WordWrap
                    text: card.modelData.text
                    color: "#f4f4f6"
                    font.family: stack.theme.font
                    font.pixelSize: 24 * look.textScale
                }
            }

            MouseArea {
                anchors.fill: parent
                onClicked: pluginScreen.dismiss(card.modelData.plugin, card.modelData.id)
            }

            NumberAnimation on x { from: 80; to: 0; duration: 180; easing.type: Easing.OutCubic }
        }
    }
}
