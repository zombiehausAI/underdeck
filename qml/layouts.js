.pragma library

// Where each part sits, per style and orientation, as [x, y, width, height] in design units:
// 2560x720 wide, 720x2560 tall. The user's own moves and sizes are applied on top.

function column(out, ids, x, y, w, h, columns, gap) {
    const rows = Math.ceil(ids.length / columns);
    ids.forEach((id, i) => {
        const alone = columns === 2 && ids.length % 2 === 1 && i === ids.length - 1;
        const width = alone ? w : (w - gap * (columns - 1)) / columns;
        const height = (h - gap * (rows - 1)) / rows;
        out[id] = [x + (i % columns) * (width + gap), y + Math.floor(i / columns) * (height + gap), width, height];
    });
}

function media(out, x, w, ys) {
    ["players", "title", "seek", "transport", "sound"].forEach((name, i) => {
        out[name] = [x, ys[i][0], w, ys[i][1]];
    });
}

function tall(style, W, H, ids) {
    const out = { clock: [40, 30, 640, 100], menu: [180, 142, 500, 72], art: [40, 232, 640, 640] };
    media(out, 40, 640, [[896, 72], [984, 150], [1144, 80], [1240, 132], [1388, 90]]);
    column(out, ids, 40, 1500, 640, H - 1540, style === "paper" ? 1 : 2, 16);
    return out;
}

function aurora(W, H, ids) {
    const side = W - 860, w = side - 788;
    const out = { art: [40, 40, H - 80, H - 80], clock: [side, 40, 340, 100], menu: [side + 340, 52, 480, 72] };
    media(out, H + 20, w - (H - 720), [[40, 72], [145, 160], [325, 80], [430, 132], [590, 90]]);
    column(out, ids, side, 152, 820, H - 192, ids.length > 8 ? 3 : 2, 16);
    return out;
}

function cockpit(W, H, ids) {
    const centre = 588, w = W - 1176;
    const out = { clock: [centre, 20, w - 500, 110], menu: [centre + w - 480, 36, 480, 72],
                  art: [centre + 20, 150, 340, 340], players: [centre + 400, 150, w - 420, 72],
                  title: [centre + 400, 235, w - 420, 140], transport: [centre + 400, 380, w - 420, 132],
                  seek: [centre + 20, 515, w - 40, 80], sound: [centre + 20, 608, w - 40, 90] };
    column(out, ids.filter(id => id === "cpu" || id === "gpu"), 24, 24, 540, H - 48, 1, 16);
    column(out, ids.filter(id => id !== "cpu" && id !== "gpu"), W - 564, 24, 540, H - 48, 1, 16);
    return out;
}

function paper(W, H, ids) {
    const x = 556, w = W - x - 736;
    const out = { clock: [48, 56, 420, 320], menu: [20, H - 112, 450, 72], players: [x, 40, w, 72],
                  art: [x, 140, 300, 300], title: [x + 348, 150, w - 348, 150],
                  transport: [x + 348, 320, w - 348, 132], seek: [x, 480, w, 80], sound: [x, 590, w, 90] };
    column(out, ids, W - 632, 20, 584, H - 40, 1, 4);
    return out;
}

function rects(style, wide, W, H, ids) {
    if (!wide)
        return tall(style, W, H, ids);
    return ({ aurora: aurora, cockpit: cockpit, paper: paper })[style](W, H, ids);
}
