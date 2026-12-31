import QtQuick
import QtQuick.Layouts

// Every sound as a button.
Rectangle {
    id: view

    required property Theme theme
    property bool browsing: false

    function open() {
        browsing = sounds.all.length === 0;
        visible = true;
    }

    visible: false
    color: "#0b0c12"

    MouseArea { anchors.fill: parent }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 16

        RowLayout {
            spacing: 12

            Label {
                theme: view.theme
                Layout.fillWidth: true
                text: view.browsing ? "Tap any sound: the board holds every sound in its folder."
                    : "Sounds play through your speakers or headset."
                color: "#f4f4f6"
                opacity: 1
                font.pixelSize: 28 * look.textScale
            }

            Choice {
                theme: view.theme
                visible: !view.browsing
                enabled: sounds.playing
                label: "Stop"
                onTapped: sounds.stop()
            }

            Choice {
                theme: view.theme
                visible: !view.browsing
                label: "Choose folder"
                onTapped: view.browsing = true
            }

            Choice {
                theme: view.theme
                label: "Close"
                onTapped: view.visible = false
            }
        }

        FileBrowser {
            visible: view.browsing
            Layout.fillWidth: true
            Layout.fillHeight: true
            theme: view.theme
            folder: sounds.folder || home
            nameFilters: ["*.wav", "*.ogg", "*.oga", "*.flac", "*.mp3"]
            onCancelled: view.browsing = false
            onPicked: path => {
                sounds.showFolderOf(path);
                view.browsing = false;
            }
        }

        GridView {
            id: grid

            visible: !view.browsing
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            cellWidth: Math.floor(width / Math.max(1, Math.floor(width / 260)))
            cellHeight: 120
            boundsBehavior: Flickable.StopAtBounds
            model: sounds.all

            delegate: Item {
                id: cell

                required property string modelData
                required property int index

                width: grid.cellWidth
                height: grid.cellHeight

                Choice {
                    anchors.fill: parent
                    anchors.margins: 6
                    theme: view.theme
                    label: cell.modelData
                    onTapped: sounds.play(cell.index)
                }
            }
        }
    }
}
