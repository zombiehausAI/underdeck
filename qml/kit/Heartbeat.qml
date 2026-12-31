import QtQuick

// A heart monitor: the trace is drawn across and wraps round, one beat for each beat of bpm.
// With no bpm the line is flat. Draws only while it can be seen.
Item {
    id: monitor

    required property var theme
    property real bpm: 0
    property color tone: theme.accent
    property real seconds: 4 // across the whole width
    readonly property int samples: 240
    // A short kick on each beat, 0 to 1, for something to pulse with.
    property real kick: 0

    property var trace: []
    property int head: 0
    property real phase: 0

    function bump(x, at, width, height) {
        return height * Math.exp(-((x - at) * (x - at)) / (2 * width * width));
    }

    // One beat: a small rise, the sharp spike, then the slower recovery.
    function wave(x) {
        return bump(x, 0.16, 0.035, 0.14) - bump(x, 0.30, 0.012, 0.16) + bump(x, 0.33, 0.014, 1.0)
            - bump(x, 0.36, 0.013, 0.30) + bump(x, 0.58, 0.055, 0.26);
    }

    function advance(steps) {
        for (let i = 0; i < steps; i++) {
            // The spike is thinner than a sample at a fast rate, so keep the furthest point.
            const step = bpm / 60 * seconds / samples;
            let value = 0;
            for (let part = 1; part <= 6; part++) {
                const at = wave((phase + step * part / 6) % 1);
                if (Math.abs(at) > Math.abs(value))
                    value = at;
            }
            if (phase < 0.33 && phase + step >= 0.33)
                kick = 1;
            phase = (phase + step) % 1;
            trace[head] = bpm > 0 ? value : 0;
            head = (head + 1) % samples;
        }
    }

    // Starts with a full screen of beats rather than an empty one.
    function fill() {
        trace = new Array(samples).fill(0);
        advance(samples - 1);
        canvas.requestPaint();
    }

    onBpmChanged: {
        if (trace.every(value => value === 0))
            fill();
    }
    Component.onCompleted: fill()

    Timer {
        interval: 33
        repeat: true
        running: monitor.visible
        onTriggered: {
            monitor.kick *= 0.82;
            monitor.advance(Math.round(monitor.samples * interval / 1000 / monitor.seconds));
            canvas.requestPaint();
        }
    }

    Canvas {
        id: canvas

        anchors.fill: parent

        onPaint: {
            const ctx = getContext("2d");
            ctx.reset();
            const step = width / (monitor.samples - 1);
            const y = value => height * 0.72 - value * height * 0.62;
            ctx.strokeStyle = Qt.alpha(monitor.tone, 0.12);
            ctx.lineWidth = 1;
            for (let x = 0; x < width; x += 32) {
                ctx.beginPath();
                ctx.moveTo(x, 0);
                ctx.lineTo(x, height);
                ctx.stroke();
            }
            for (let line = 0; line < height; line += 32) {
                ctx.beginPath();
                ctx.moveTo(0, line);
                ctx.lineTo(width, line);
                ctx.stroke();
            }
            // Oldest first, fading in towards the newest, with a gap ahead of the pen.
            ctx.lineWidth = 4;
            ctx.lineJoin = "round";
            const parts = 8, gap = 10;
            for (let part = 0; part < parts; part++) {
                ctx.strokeStyle = Qt.alpha(monitor.tone, 0.15 + 0.85 * (part + 1) / parts);
                ctx.beginPath();
                const from = Math.floor(part * (monitor.samples - gap) / parts);
                const to = Math.floor((part + 1) * (monitor.samples - gap) / parts);
                let pen = false;
                for (let i = from; i <= to && i < monitor.samples - gap; i++) {
                    const at = (monitor.head + gap + i) % monitor.samples;
                    if (at === 0)
                        pen = false; // where the screen wraps
                    if (pen)
                        ctx.lineTo(at * step, y(monitor.trace[at]));
                    else
                        ctx.moveTo(at * step, y(monitor.trace[at]));
                    pen = true;
                }
                ctx.stroke();
            }
            const last = (monitor.head + monitor.samples - 1) % monitor.samples;
            ctx.fillStyle = monitor.tone;
            ctx.beginPath();
            ctx.arc(last * step, y(monitor.trace[last]), 6, 0, Math.PI * 2);
            ctx.fill();
        }
    }
}
