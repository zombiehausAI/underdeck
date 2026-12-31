import QtQuick

// Games and applications; tap one to start it.
Rectangle {
    id: list

    required property Theme theme
    property string page: "Games"
    property bool choosing: false // tapping marks favourites instead of starting

    function open() {
        choosing = false;
        games.refresh();
        apps.refresh();
        visible = true;
    }

    visible: false
    color: "#f20b0c12"

    MouseArea { anchors.fill: parent }

    Row {
        x: list.theme.gap
        y: 24
        spacing: 12

        Repeater {
            model: ["Games", "Apps"]

            Choice {
                required property string modelData

                theme: list.theme
                label: modelData
                on: list.page === modelData
                onTapped: {
                    list.page = modelData;
                    list.choosing = false;
                }
            }
        }
    }

    Row {
        anchors.right: parent.right
        anchors.rightMargin: list.theme.gap
        y: 24
        spacing: 12

        Choice {
            theme: list.theme
            visible: list.page === "Apps"
            label: list.choosing ? "Tap your favourites, then here" : "Favourites"
            on: list.choosing
            onTapped: list.choosing = !list.choosing
        }

        Choice {
            theme: list.theme
            label: "Close"
            onTapped: list.visible = false
        }
    }

    Label {
        theme: list.theme
        visible: list.page === "Games" && games.recent.length === 0
        anchors.centerIn: parent
        text: "No Steam games were found on this computer."
        color: "#f4f4f6"
        opacity: 1
        font.pixelSize: 36
    }

    GridView {
        anchors.fill: parent
        anchors.margins: list.theme.gap
        anchors.topMargin: 120
        visible: list.page === "Games"
        clip: true
        cellWidth: Math.floor(width / Math.max(1, Math.floor(width / 280)))
        cellHeight: Math.min(height, 440)
        boundsBehavior: Flickable.StopAtBounds
        model: games.recent

        delegate: GameEntry {
            width: GridView.view.cellWidth
            height: GridView.view.cellHeight
            onTapped: {
                games.launch(modelData.id);
                list.visible = false;
            }
        }
    }

    GridView {
        id: appGrid

        // Choosing a favourite reorders the list; stay where the user was.
        property real keptY: 0

        anchors.fill: parent
        anchors.margins: list.theme.gap
        anchors.topMargin: 120
        visible: list.page === "Apps"
        clip: true
        cellWidth: Math.floor(width / Math.max(1, Math.floor(width / 220)))
        cellHeight: Math.min(height, 270)
        boundsBehavior: Flickable.StopAtBounds
        model: apps.all
        onModelChanged: contentY = keptY

        delegate: AppButton {
            width: GridView.view.cellWidth
            height: GridView.view.cellHeight
            onTapped: {
                if (list.choosing) {
                    appGrid.keptY = appGrid.contentY;
                    apps.toggleFavourite(modelData.id);
                } else {
                    apps.launch(modelData.id);
                    list.visible = false;
                }
            }
        }
    }
}
