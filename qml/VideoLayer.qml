import QtQuick
import QtMultimedia

// A silent, looping video.
Video {
    property string path
    property string fit: "fill"

    source: path ? "file://" + encodeURI(path).replace(/#/g, "%23") : ""
    fillMode: fit === "stretch" ? VideoOutput.Stretch
        : fit === "fit" ? VideoOutput.PreserveAspectFit : VideoOutput.PreserveAspectCrop
    loops: MediaPlayer.Infinite
    muted: true
    volume: 0
    onSourceChanged: play()
    Component.onCompleted: play()
}
