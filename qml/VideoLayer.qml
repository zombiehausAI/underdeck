import QtQuick
import QtMultimedia

// A silent, looping video.
Video {
    property string path
    property string fit: "fill"
    property bool held: false // while a game runs

    source: path ? "file://" + encodeURI(path).replace(/#/g, "%23") : ""
    fillMode: fit === "stretch" ? VideoOutput.Stretch
        : fit === "fit" ? VideoOutput.PreserveAspectFit : VideoOutput.PreserveAspectCrop
    loops: MediaPlayer.Infinite
    muted: true
    volume: 0
    onSourceChanged: held ? pause() : play()
    onHeldChanged: held ? pause() : play()
    Component.onCompleted: held ? pause() : play()
}
