import QtQuick
import QtQuick.Effects

// What lies behind everything: a colour, a gradient, the cover, a picture or a video.
Item {
    id: back

    required property Theme theme
    readonly property string kind: theme.backgroundKind
    readonly property string file: look.values["bg.picture"] ?? ""
    readonly property real dim: (look.values["bg.dim"] ?? 0) / 100
    readonly property real blur: (look.values["bg.blur"] ?? 0) / 100
    readonly property string fit: look.values["bg.fit"] ?? "fill"
    readonly property var fillModes: ({ fill: Image.PreserveAspectCrop, fit: Image.PreserveAspectFit,
                                        stretch: Image.Stretch, tile: Image.Tile })

    // See-through here shows the desktop wallpaper.
    opacity: theme.alpha("background")

    Rectangle {
        anchors.fill: parent
        color: back.theme.background
    }

    Rectangle {
        anchors.fill: parent
        visible: back.kind === "gradient"
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: back.theme.accent }
            GradientStop { position: 1; color: back.theme.background }
        }
    }

    // The cover, blurred large, colours the screen.
    Image {
        id: washSource

        anchors.fill: parent
        source: back.kind === "cover" ? cover.source : ""
        sourceSize: Qt.size(64, 64)
        fillMode: Image.PreserveAspectCrop
        visible: false
    }

    MultiEffect {
        anchors.fill: parent
        source: washSource
        visible: back.kind === "cover" && washSource.status === Image.Ready
        blurEnabled: true
        blur: 1
        blurMax: 64
        blurMultiplier: 2
        autoPaddingEnabled: false
        opacity: 0.34
    }

    // A still or animated picture.
    AnimatedImage {
        id: picture

        anchors.fill: parent
        source: back.kind === "picture" && back.file ? "file://" + encodeURI(back.file).replace(/#/g, "%23") : ""
        fillMode: back.fillModes[back.fit]
        visible: back.blur === 0
        asynchronous: true
    }

    MultiEffect {
        anchors.fill: parent
        source: picture
        visible: back.kind === "picture" && back.blur > 0
        blurEnabled: true
        blur: back.blur
        blurMax: 64
        autoPaddingEnabled: false
    }

    // Loaded only when wanted, so a system without Qt Multimedia still runs.
    Loader {
        anchors.fill: parent
        active: back.kind === "video" && back.file !== ""
        source: active ? "VideoLayer.qml" : ""
        onLoaded: {
            item.path = Qt.binding(() => back.file);
            item.fit = Qt.binding(() => back.fit);
            item.held = Qt.binding(() => games.running.name !== undefined);
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "black"
        opacity: back.dim
        visible: ["picture", "video", "gradient", "cover"].includes(back.kind)
    }
}
