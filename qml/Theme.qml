import QtQuick

// Every appearance value, worked out from the style and what the user chose over it.
QtObject {
    id: theme

    readonly property var v: look.values
    readonly property string style: v["style"] ?? "aurora"
    readonly property var base: ({
        aurora: { bg: "#0b0c12", ink: "#f7f5ff", accent: cover.first, card: 11, corner: 36,
                  tones: { cpu: "#7ce7ff", gpu: "#c9a7ff", ram: "#8dffb8" } },
        cockpit: { bg: "#07090b", ink: "#eef3f4", accent: "#ffb020", card: 6, corner: 18,
                   tones: { cpu: "#2fe0c2", gpu: "#ffb020", ram: "#5cb8ff" } },
        paper: { bg: "#ece7dd", ink: "#1c1a17", accent: "#d9481c", card: 0, corner: 6,
                 tones: { cpu: "#1c1a17", gpu: "#d9481c", ram: "#2f6f62" } }
    })[style]

    readonly property string backgroundKind: v["bg.kind"] ?? (style === "aurora" ? "cover" : "plain")
    readonly property color background: v["bg.color"] ?? base.bg
    // Text follows a chosen background, so a colour pick cannot make it unreadable.
    readonly property color ink: v["ink"] ?? (["picture", "video"].includes(backgroundKind) ? "#f7f6f2"
        : v["bg.color"] ? readableOn(background) : base.ink)
    readonly property color dim: fade(ink, 0.72)
    readonly property color chip: fade(ink, 0.11)
    readonly property color rail: fade(ink, 0.18)
    readonly property color card: fade(ink, (v["card"] ?? base.card) / 100 * alpha("cards"))
    readonly property color accent: v["accent"] ?? base.accent
    readonly property color accentInk: readableOn(accent)
    readonly property color sheet: "#1b1d26"
    readonly property string font: v["font"] ?? "Noto Sans"
    readonly property int corner: v["corner"] ?? base.corner
    readonly property int gap: 40

    function alpha(name) {
        return (v["alpha." + name] ?? 100) / 100;
    }

    function fade(colour, amount) {
        return Qt.rgba(colour.r, colour.g, colour.b, amount);
    }

    function readableOn(colour) {
        const c = Qt.color(colour);
        const linear = x => x <= 0.04045 ? x / 12.92 : Math.pow((x + 0.055) / 1.055, 2.4);
        return 0.2126 * linear(c.r) + 0.7152 * linear(c.g) + 0.0722 * linear(c.b) > 0.18 ? "#14130f" : "#f7f6f2";
    }

    function tone(id) {
        const pair = { vram: "gpu", net: "cpu", disk: "ram", fans: "cpu" };
        return v["tone." + id] ?? base.tones[pair[id] ?? id] ?? accent;
    }
}
