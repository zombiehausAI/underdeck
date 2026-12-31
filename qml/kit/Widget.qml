import QtQuick
import ".." as Host

// One of Underdeck's own parts, wherever the page puts it. kind is "media", "clock", or a
// tile's id such as "obs", "cpu" or "todo".
Item {
    id: widget

    required property var theme
    required property string kind

    Loader {
        anchors.fill: parent
        sourceComponent: widget.kind === "" ? null : widget.kind === "media" ? music : widget.kind === "clock" ? clock : tile
    }

    Component {
        id: music

        Host.MediaPanel { theme: widget.theme }
    }
    Component {
        id: clock

        Host.Clock { theme: widget.theme }
    }
    Component {
        id: tile

        Host.TileHost {
            theme: widget.theme
            kind: widget.kind
        }
    }
}
