import QtQuick
import ".." as Host

// The plugin's pages, to tap between.
Row {
    id: tabs

    required property var theme
    required property var plugin

    spacing: 12

    Repeater {
        model: tabs.plugin.pages

        Host.Btn {
            required property var modelData
            readonly property bool on: pluginScreen.page === modelData.id

            theme: tabs.theme
            fixed: true
            label: modelData.name
            color: on ? tabs.theme.accent : tabs.theme.chip
            ink: on ? tabs.theme.accentInk : tabs.theme.ink
            onTapped: pluginScreen.select(modelData.id)
        }
    }
}
