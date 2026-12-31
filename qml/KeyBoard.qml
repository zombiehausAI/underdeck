import QtQuick
import "keys.js" as Keys

// A whole keyboard. A tap on Shift, Ctrl, Alt or Super holds it for the next key, a second tap
// lets it go (so two taps on Super press Super alone), and holding it keeps it until tapped.
Item {
    id: board

    required property Theme theme
    property var target: remote // what the keys are pressed on
    // Only what typing text needs, for where there is less height.
    property bool compact: false
    readonly property var rows: !compact ? Keys.rows : Keys.rows.slice(1).map(row =>
        row.filter(one => [102, 107, 104, 109, 110, 99, 127, 125, 56, 100].indexOf(one[0]) < 0))
    property var held: ({}) // by code: "once" or "locked"
    readonly property bool shifted: Keys.shifts.some(code => held[code] !== undefined)
    readonly property real rowHeight: (height - 8 * (rows.length - 1)) / rows.length

    function mark(code, how) {
        const next = Object.assign({}, held);
        if (how)
            next[code] = how;
        else
            delete next[code];
        held = next;
    }

    function reset() {
        held = ({});
    }

    function down(code) {
        if (Keys.modifiers.indexOf(code) < 0) {
            board.target.key(code, true);
        } else if (held[code]) {
            board.target.key(code, false);
            mark(code, null);
        } else {
            board.target.key(code, true);
            mark(code, "once");
            lock.code = code;
            lock.restart();
        }
    }

    function up(code) {
        if (Keys.modifiers.indexOf(code) >= 0) {
            if (lock.code === code)
                lock.stop();
            return;
        }
        board.target.key(code, false);
        for (const one of Object.keys(held)) {
            if (held[one] === "once") {
                board.target.key(Number(one), false);
                mark(one, null);
            }
        }
    }

    Timer {
        id: lock

        property int code: 0

        interval: 500
        onTriggered: board.mark(code, "locked")
    }

    Column {
        spacing: 8

        Repeater {
            model: board.rows

            Row {
                id: line

                required property var modelData
                readonly property real units: modelData.reduce((sum, one) => sum + one[1], 0)
                readonly property real unit: (board.width - 8 * (modelData.length - 1)) / units

                spacing: 8

                Repeater {
                    model: line.modelData

                    KeyCap {
                        required property var modelData
                        readonly property int code: modelData[0]
                        // What the user's layout types here, if it types anything.
                        readonly property var typed: keyLabels.all[code] ?? null
                        readonly property string plain: typed ? typed[0] : modelData[2]
                        readonly property string other: typed ? typed[1] : modelData[3] ?? ""
                        readonly property bool letter: plain.length === 1 && plain.toUpperCase() !== plain

                        theme: board.theme
                        width: modelData[1] * line.unit
                        height: board.rowHeight
                        label: letter ? (board.shifted ? plain.toUpperCase() : plain)
                            : board.shifted && other ? other : plain
                        above: letter || board.shifted || other === plain ? "" : other
                        lit: board.held[code] !== undefined
                        locked: board.held[code] === "locked"
                        onPressed: board.down(code)
                        onReleased: board.up(code)
                    }
                }
            }
        }
    }
}
