import QtQuick
import QtQuick.Layouts

// The photo frame on the whole screen. Swipe for the next; tap for the controls.
Rectangle {
    id: view

    required property Theme theme
    property bool browsing: false
    property bool controls: true

    function open() {
        browsing = photos.current.toString() === "";
        controls = true;
        visible = true;
    }

    visible: false
    color: "black"
    onVisibleChanged: photos.watch(visible)

    MouseArea {
        property real from: 0

        anchors.fill: parent
        onPressed: mouse => from = mouse.x
        onReleased: mouse => {
            if (Math.abs(mouse.x - from) > 80)
                photos.step(mouse.x < from ? 1 : -1);
            else
                view.controls = !view.controls;
        }
    }

    Image {
        anchors.fill: parent
        visible: !view.browsing
        source: view.visible ? photos.current : ""
        sourceSize.width: 2560
        autoTransform: true
        fillMode: Image.PreserveAspectFit
        asynchronous: true
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        visible: view.browsing
        spacing: 12

        Label {
            theme: view.theme
            text: "Tap any picture: the frame shows every picture in its folder."
            color: "#f4f4f6"
            opacity: 1
            font.pixelSize: 28 * look.textScale
        }

        FileBrowser {
            Layout.fillWidth: true
            Layout.fillHeight: true
            theme: view.theme
            folder: photos.folder || home
            onCancelled: {
                view.browsing = false;
                if (photos.current.toString() === "")
                    view.visible = false;
            }
            onPicked: (path, video) => {
                if (!video) {
                    photos.showFolderOf(path);
                    view.browsing = false;
                }
            }
        }
    }

    Row {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 24
        spacing: 12
        visible: view.controls && !view.browsing

        Choice {
            theme: view.theme
            label: "Choose folder"
            onTapped: view.browsing = true
        }

        Choice {
            theme: view.theme
            label: "Close"
            onTapped: view.visible = false
        }
    }
}
