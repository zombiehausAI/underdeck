import QtQuick
import QtQuick.Layouts
import Qt.labs.folderlistmodel

// Picks a picture or video by touch. A system file dialog would open behind the dashboard.
ColumnLayout {
    id: browser

    required property Theme theme
    property string folder: home
    signal picked(string path, bool video)
    signal cancelled()

    property var nameFilters: ["*.png", "*.jpg", "*.jpeg", "*.gif", "*.webp", "*.mp4", "*.webm", "*.mkv", "*.mov"]
    readonly property var videoTypes: ["mp4", "webm", "mkv", "mov"]

    spacing: 12

    RowLayout {
        spacing: 12

        Choice {
            theme: browser.theme
            label: "Home"
            onTapped: browser.folder = home
        }

        Choice {
            theme: browser.theme
            label: "Up"
            enabled: browser.folder !== "/"
            onTapped: browser.folder = browser.folder.replace(/\/[^\/]*$/, "") || "/"
        }

        Label {
            theme: browser.theme
            Layout.fillWidth: true
            text: browser.folder
            color: "#a9abb6"
            opacity: 1
            elide: Text.ElideMiddle
            font.pixelSize: 24 * look.textScale
        }

        Choice {
            theme: browser.theme
            label: "Cancel"
            onTapped: browser.cancelled()
        }
    }

    GridView {
        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        cellWidth: Math.floor(width / Math.max(1, Math.floor(width / 240)))
        cellHeight: 200
        boundsBehavior: Flickable.StopAtBounds

        model: FolderListModel {
            folder: "file://" + encodeURI(browser.folder).replace(/#/g, "%23")
            showDirsFirst: true
            nameFilters: browser.nameFilters
            caseSensitive: false
        }

        delegate: Item {
            id: entry

            required property string fileName
            required property string filePath
            required property url fileUrl
            required property bool fileIsDir
            readonly property bool video: browser.videoTypes.includes(fileName.split(".").pop().toLowerCase())

            width: GridView.view.cellWidth
            height: GridView.view.cellHeight

            Rectangle {
                anchors.fill: parent
                anchors.margins: 6
                radius: 16
                color: "#2a2d37"
                clip: true

                Image {
                    anchors.fill: parent
                    anchors.bottomMargin: 36
                    source: !entry.fileIsDir && !entry.video && /\.(png|jpe?g|gif|webp)$/i.test(entry.fileName) ? entry.fileUrl : ""
                    sourceSize: Qt.size(256, 256)
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                }

                Icon {
                    anchors.centerIn: parent
                    visible: entry.fileIsDir || entry.video
                    path: entry.fileIsDir ? "M3 5h6l2 2h10v12H3z" : "M7 4l13 8-13 8z"
                    color: "#a9abb6"
                    size: 64
                }

                Label {
                    theme: browser.theme
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 6
                    x: 10
                    width: parent.width - 20
                    text: entry.fileName
                    color: "#f4f4f6"
                    opacity: 1
                    elide: Text.ElideMiddle
                    font.pixelSize: 20 * look.textScale
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        if (entry.fileIsDir)
                            browser.folder = entry.filePath;
                        else
                            browser.picked(entry.filePath, entry.video);
                    }
                }
            }
        }
    }
}
