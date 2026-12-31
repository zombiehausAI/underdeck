import QtQuick

// Games and applications; tap one to start it.
Rectangle {
    id: list

    required property Theme theme
    property string page: "Games"
    property string choosing: "" // "favourite" or "game": tapping marks instead of starting
    // Steam's library first, then the other programs that are games.
    readonly property var played: games.recent.concat(apps.all.filter(app => app.game)
        .map(app => ({ id: app.id, name: app.name, icon: app.icon, art: "", other: true })))

    function open() {
        choosing = "";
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
                    list.choosing = "";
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
            visible: list.page === "Apps" && list.choosing !== "game"
            label: list.choosing ? "Tap your favourites, then here" : "Favourites"
            on: list.choosing === "favourite"
            onTapped: list.choosing = list.choosing ? "" : "favourite"
        }

        // For games from elsewhere that are not filed as such.
        Choice {
            theme: list.theme
            visible: list.page === "Apps" && list.choosing !== "favourite"
            label: list.choosing ? "Tap your games, then here" : "Mark games"
            on: list.choosing === "game"
            onTapped: list.choosing = list.choosing ? "" : "game"
        }

        Choice {
            theme: list.theme
            label: "Close"
            onTapped: list.visible = false
        }
    }

    Label {
        theme: list.theme
        visible: list.page === "Games" && list.played.length === 0
        anchors.centerIn: parent
        text: "No games were found. Add one under Apps, Mark games."
        color: "#f4f4f6"
        opacity: 1
        font.pixelSize: 36 * look.textScale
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
        model: list.played

        delegate: GameEntry {
            width: GridView.view.cellWidth
            height: GridView.view.cellHeight
            onTapped: {
                if (modelData.other)
                    apps.launch(modelData.id);
                else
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
            marked: list.choosing === "game" ? modelData.game : modelData.favourite
            onTapped: {
                if (list.choosing) {
                    appGrid.keptY = appGrid.contentY;
                    if (list.choosing === "game")
                        apps.toggleGame(modelData.id);
                    else
                        apps.toggleFavourite(modelData.id);
                } else {
                    apps.launch(modelData.id);
                    list.visible = false;
                }
            }
        }
    }
}
