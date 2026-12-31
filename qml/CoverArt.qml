import QtQuick
import QtQuick.Effects

// The cover with rounded corners, or a note when there is none.
Item {
    id: art

    required property Theme theme

    opacity: theme.alpha("art")

    Rectangle {
        anchors.fill: parent
        radius: art.theme.corner
        color: art.theme.chip
        visible: picture.status !== Image.Ready

        Icon {
            anchors.centerIn: parent
            path: "M12 3v10.55A4 4 0 1 0 14 17V7h4V3z"
            color: art.theme.dim
            size: parent.width * 0.3
        }
    }

    Image {
        id: picture

        anchors.fill: parent
        source: cover.source
        fillMode: Image.PreserveAspectCrop
        sourceSize: Qt.size(art.width, art.height)
        visible: false
    }

    Rectangle {
        id: corners

        anchors.fill: parent
        radius: art.theme.corner
        visible: false
        layer.enabled: true
    }

    MultiEffect {
        anchors.fill: parent
        source: picture
        visible: picture.status === Image.Ready
        maskEnabled: true
        maskSource: corners
        maskThresholdMin: 0.5
        maskSpreadAtMin: 1
    }
}
