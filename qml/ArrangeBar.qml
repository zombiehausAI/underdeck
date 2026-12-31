import QtQuick

// The bar shown while moving and resizing parts.
Item {
    id: bar

    required property Theme theme
    required property var board

    width: row.width
    height: row.height

    Rectangle {
        anchors.centerIn: parent
        width: row.width + 24
        height: row.height + 16
        radius: height / 2
        color: "#181a20"
    }

    Row {
        id: row

        spacing: 12

        Choice {
            theme: bar.theme
            label: "Hide or show"
            // The clock may move but not vanish; the other parts may do both.
            enabled: bar.board.chosen !== "" && bar.board.chosen !== "clock"
            onTapped: {
                const key = bar.board.prefix + bar.board.chosen, place = look.values[key] ?? {};
                look.set(key, Object.assign({}, place, { gone: !place.gone }));
            }
        }

        Choice {
            theme: bar.theme
            label: "Reset layout"
            onTapped: look.removePrefix(bar.board.prefix)
        }

        Choice {
            theme: bar.theme
            label: "Done"
            color: "#4a6fd6"
            onTapped: {
                bar.board.arranging = false;
                bar.board.chosen = "";
            }
        }
    }
}
