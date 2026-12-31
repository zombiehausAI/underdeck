import QtQuick

// Text in the chosen font and colour, with the user's text transparency.
Text {
    required property Theme theme

    textFormat: Text.PlainText
    elide: Text.ElideRight
    color: theme.ink
    opacity: theme.alpha("text")
    font.family: theme.font
}
