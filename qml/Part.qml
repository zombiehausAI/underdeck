import QtQuick

// One movable piece of the dashboard. While arranging, drag it to move it and drag the
// corner to resize it.
Item {
    id: part

    required property string name
    required property var rect // [x, y, width, height] from the style's layout
    required property string prefix // "place.<style>.<orientation>."
    required property bool arranging
    property string chosen: ""
    default property alias content: holder.data
    signal picked(string name)

    readonly property var place: look.values[prefix + name] ?? ({})
    // The position while a finger is on it, before it is stored.
    property var live: null
    readonly property var now: live ?? place

    function store(changes) {
        look.set(prefix + name, Object.assign({}, place, changes));
    }

    visible: rect !== undefined && (arranging || !now.gone)
    x: (rect ? rect[0] : 0) + (now.x ?? 0)
    y: (rect ? rect[1] : 0) + (now.y ?? 0)
    width: rect ? rect[2] : 0
    height: rect ? rect[3] : 0
    scale: now.size ?? 1
    transformOrigin: Item.TopLeft

    Item {
        id: holder

        anchors.fill: parent
        opacity: part.now.gone ? 0.25 : 1
    }

    Rectangle {
        anchors.fill: parent
        visible: part.arranging
        color: "transparent"
        border.color: part.chosen === part.name ? "#ffd23f" : "white"
        border.width: part.chosen === part.name ? 6 : 2

        MouseArea {
            property point start
            property var from

            anchors.fill: parent
            preventStealing: true
            onPressed: mouse => {
                part.picked(part.name);
                start = mapToItem(part.parent, mouse.x, mouse.y);
                from = Object.assign({}, part.place);
            }
            onPositionChanged: mouse => {
                const at = mapToItem(part.parent, mouse.x, mouse.y);
                const snap = v => Math.round(v / 8) * 8;
                part.live = Object.assign({}, from, { x: snap((from.x ?? 0) + at.x - start.x),
                                                      y: snap((from.y ?? 0) + at.y - start.y) });
            }
            onReleased: {
                const live = part.live;
                part.live = null;
                if (!live)
                    return;
                // A part dropped with its middle off the screen stays where it was.
                const cx = part.rect[0] + live.x + part.width * part.scale / 2;
                const cy = part.rect[1] + live.y + part.height * part.scale / 2;
                if (cx >= 0 && cy >= 0 && cx <= part.parent.width && cy <= part.parent.height)
                    part.store(live);
            }
        }

        Rectangle {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            width: 56
            height: 56
            color: parent.border.color

            MouseArea {
                anchors.fill: parent
                preventStealing: true
                onPositionChanged: mouse => {
                    const at = mapToItem(part.parent, mouse.x, mouse.y);
                    const size = Math.max(0.4, Math.min(3, (at.x - part.x) / part.width));
                    part.live = Object.assign({}, part.place, { size: Math.round(size * 20) / 20 });
                }
                onReleased: {
                    const live = part.live;
                    part.live = null;
                    if (live)
                        part.store(live);
                }
            }
        }
    }
}
