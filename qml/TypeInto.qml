import QtQuick
import "keys.js" as Keys

// The on-screen keyboard's keys, typed into one of the dashboard's own text boxes.
QtObject {
    id: typist

    property Item input: null
    property var held: ({})
    property bool caps: false
    signal dismissed()

    function key(code, down) {
        if (Keys.modifiers.indexOf(code) >= 0) {
            held[code] = down;
        } else if (down && input) {
            press(code);
        }
    }

    function put(text) {
        if (input.selectionStart !== input.selectionEnd)
            input.remove(input.selectionStart, input.selectionEnd);
        input.insert(input.cursorPosition, text);
    }

    function erase(forward) {
        const at = input.cursorPosition;
        if (input.selectionStart !== input.selectionEnd)
            input.remove(input.selectionStart, input.selectionEnd);
        else if (forward)
            input.remove(at, Math.min(input.length, at + 1));
        else
            input.remove(Math.max(0, at - 1), at);
    }

    function press(code) {
        if (held[29]) { // Ctrl
            if (code === 30)
                input.selectAll();
            else if (code === 46)
                input.copy();
            else if (code === 47)
                input.paste();
            else if (code === 45)
                input.cut();
        } else if (code === 14 || code === 111) {
            erase(code === 111);
        } else if (code === 28) {
            // A box of several lines has no "accepted": there Enter starts a new one.
            typeof input.accepted === "function" ? input.accepted() : put("\n");
        } else if (code === 1) {
            dismissed();
        } else if (code === 105 || code === 106) {
            input.cursorPosition = Math.max(0, Math.min(input.length, input.cursorPosition + (code === 105 ? -1 : 1)));
        } else if (code === 102 || code === 107) {
            input.cursorPosition = code === 102 ? 0 : input.length;
        } else if (code === 58) {
            caps = !caps;
        } else if (code === 57) {
            put(" ");
        } else {
            type(code);
        }
    }

    function type(code) {
        let entry = null;
        for (const row of Keys.rows)
            entry = entry ?? row.find(one => one[0] === code) ?? null;
        const typed = keyLabels.all[code] ?? null;
        const plain = typed ? typed[0] : entry?.[2] ?? "";
        if (plain.length !== 1 || "↑↓←→☰⌫".indexOf(plain) >= 0)
            return;
        const shift = Keys.shifts.some(one => held[one]);
        const letter = plain.toUpperCase() !== plain;
        const other = typed ? typed[1] : entry?.[3] ?? "";
        put(letter ? (shift !== caps ? plain.toUpperCase() : plain) : shift && other ? other : plain);
    }
}
