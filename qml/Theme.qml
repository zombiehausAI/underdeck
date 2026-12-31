import QtQuick

// Every appearance value, worked out from the style and what the user chose over it. A plugin
// may start from kit/Skin.qml and set any of these for its own screen.
QtObject {
    id: theme

    property var v: look.values
    property string style: v["style"] ?? "cockpit"
    property var base: ({
        aurora: { bg: "#0b0c12", ink: "#f7f5ff", accent: cover.first, card: 11, corner: 36,
                  tones: { cpu: "#7ce7ff", gpu: "#c9a7ff", ram: "#8dffb8" } },
        cockpit: { bg: "#07090b", ink: "#eef3f4", accent: "#ffb020", card: 6, corner: 18,
                   tones: { cpu: "#2fe0c2", gpu: "#ffb020", ram: "#5cb8ff" } },
        ambient: { bg: "#050608", ink: "#f4f4f8", accent: cover.first, card: 8, corner: 30,
                   tones: { cpu: "#7ce7ff", gpu: "#c9a7ff", ram: "#8dffb8" } },
        paper: { bg: "#ece7dd", ink: "#1c1a17", accent: "#d9481c", card: 0, corner: 6,
                 tones: { cpu: "#1c1a17", gpu: "#d9481c", ram: "#2f6f62" } }
    })[style]

    property string backgroundKind: v["bg.kind"] ?? (style === "aurora" || style === "ambient" ? "cover" : "plain")
    property color background: v["bg.color"] ?? base.bg
    property color glow: v["bg.color2"] ?? accent // where a gradient starts
    // Text follows a chosen background, so a colour pick cannot make it unreadable.
    property color ink: v["ink"] ?? (["picture", "video"].includes(backgroundKind) ? "#f7f6f2"
        : v["bg.color"] ? readableOn(background) : base.ink)
    property color dim: fade(ink, 0.72)
    property color chip: fade(ink, 0.11)
    property color rail: fade(ink, 0.18)
    property color card: fade(ink, (v["card"] ?? base.card) / 100 * alpha("cards"))
    property color accent: v["accent"] ?? base.accent
    property color accentInk: readableOn(accent)
    property color warning: "#ffb020"
    property color danger: "#ff4d5e"
    property color sheet: "#1b1d26"
    property string font: v["font"] ?? "Noto Sans"
    property int corner: v["corner"] ?? base.corner
    property int gap: 40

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
