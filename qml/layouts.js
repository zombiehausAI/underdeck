.pragma library

// Where each part sits, per style and orientation, as [x, y, width, height] in design units:
// 2560x720 wide, 720x2560 tall. The user's own moves and sizes are applied on top.

// Tiles that only show once they are asked for, under Customise, Panels.
var optional = ["processes", "calendar", "clocks", "todo", "photos", "spectrum", "updates", "sounds",
                "notes", "home", "friends", "rgb", "shortcuts", "shortcuts2", "shortcuts3",
                "audio", "downloads", "power", "drives",
                "brightness", "remote", "twitch", "watch"];
// Of those, the ones ConnectedTile draws.
var connected = ["notes", "home", "friends", "rgb"];

// paged leaves room under the tiles for the page dots.
function column(out, ids, x, y, w, h, columns, gap, paged) {
    out.swipe = [x, y, w, h];
    if (paged) {
        out.pager = [x, y + h - 56, w, 56];
        h -= 56 + Math.max(gap, 8);
    }
    // Rows of buttons need the column's whole width, so they get rows of their own at the foot.
    for (const name of ["actions", "obs"]) {
        if (ids.indexOf(name) >= 0) {
            const foot = 112;
            out[name] = [x, y + h - foot, w, foot];
            ids = ids.filter(id => id !== name);
            h -= foot + Math.max(gap, 12);
        }
    }
    // Rather more columns than tiles too short to read.
    const height = count => (h - gap * (Math.ceil(ids.length / count) - 1)) / Math.ceil(ids.length / count);
    while (height(columns) < 80 && columns < Math.floor(w / 260))
        columns++;
    const rows = Math.ceil(ids.length / columns);
    ids.forEach((id, i) => {
        const alone = columns === 2 && ids.length % 2 === 1 && i === ids.length - 1;
        const width = alone ? w : (w - gap * (columns - 1)) / columns;
        const tall = height(columns);
        out[id] = [x + (i % columns) * (width + gap), y + Math.floor(i / columns) * (tall + gap), width, tall];
    });
}

function media(out, x, w, ys) {
    ["players", "title", "seek", "transport", "sound"].forEach((name, i) => {
        out[name] = [x, ys[i][0], w, ys[i][1]];
    });
}

function tall(style, W, H, ids, paged) {
    const out = { clock: [40, 30, 640, 100], menu: [180, 142, 500, 72], art: [40, 232, 640, 640] };
    media(out, 40, 640, [[896, 72], [984, 150], [1144, 80], [1240, 132], [1388, 90]]);
    column(out, ids, 40, 1500, 640, H - 1540, style === "paper" ? 1 : 2, 16, paged);
    return out;
}

function aurora(W, H, ids, paged) {
    const side = W - 860, w = side - 788;
    const out = { art: [40, 40, H - 80, H - 80], clock: [side, 40, 340, 100], menu: [side + 340, 52, 480, 72] };
    media(out, H + 20, w - (H - 720), [[40, 72], [145, 160], [325, 80], [430, 132], [590, 90]]);
    column(out, ids, side, 152, 820, H - 192, ids.filter(id => id !== "actions" && id !== "obs").length > 8 ? 3 : 2, 16, paged);
    return out;
}

function cockpit(W, H, ids, paged) {
    const centre = 588, w = W - 1176;
    const out = { clock: [centre, 20, w - 500, 110], menu: [centre + w - 480, 36, 480, 72],
                  art: [centre + 20, 150, 340, 340], players: [centre + 400, 150, w - 420, 72],
                  title: [centre + 400, 235, w - 420, 140], transport: [centre + 400, 380, w - 420, 132],
                  seek: [centre + 20, 515, w - 40, 80], sound: [centre + 20, 608, w - 40, 90] };
    column(out, ids.filter(id => id === "cpu" || id === "gpu"), 24, 24, 540, H - 48, 1, 16);
    column(out, ids.filter(id => id !== "cpu" && id !== "gpu"), W - 564, 24, 540, H - 48, 1, 16, paged);
    return out;
}

function paper(W, H, ids, paged) {
    const x = 556, w = W - x - 736;
    const out = { clock: [48, 56, 420, 320], menu: [20, H - 112, 450, 72], players: [x, 40, w, 72],
                  art: [x, 140, 300, 300], title: [x + 348, 150, w - 348, 150],
                  transport: [x + 348, 320, w - 348, 132], seek: [x, 480, w, 80], sound: [x, 590, w, 90] };
    column(out, ids, W - 632, 20, 584, H - 40, 1, 4, paged);
    return out;
}

// Music on the left, tiles on the right. The styles keep their colours but share this shape.
function deck(W, H, ids, paged) {
    const media = Math.round(W * 0.47), x = 32, side = media + 64;
    const art = 360;
    const out = { clock: [x, 24, 420, 96], menu: [W - 832, 32, 800, 72], art: [x, 140, art, art],
                  players: [x + art + 24, 140, media - art - 24, 72],
                  title: [x + art + 24, 232, media - art - 24, 200], seek: [x, H - 444, media, 90],
                  transport: [x, H - 322, media, 150], sound: [x, H - 142, media, 110] };
    column(out, ids, side, 140, W - side - 32, H - 172, ids.length > 10 ? 3 : 2, 16, paged);
    return out;
}

// With the media player turned off, the tiles and the volume bar take its room.
function quiet(style, shape, W, H, ids, paged) {
    // Wider than a column beside the music, so there are up to `most` columns, in two rows.
    const count = ids.filter(id => id !== "actions" && id !== "obs").length;
    const columns = most => count < 4 ? Math.max(1, count) : Math.min(most, Math.ceil(count / 2));
    if (style === "ambient") {
        if (shape === "tall")
            return { menu: [180, 60, 500, 72], clock: [40, 600, 640, 500], sound: [40, 1240, 640, 90] };
        if (shape === "deck")
            return { menu: [W - 832, 32, 800, 72], clock: [60, 300, W - 120, 380] };
        return { menu: [W - 832, 24, 800, 72], clock: [80, 110, W - 160, 440], sound: [(W - 1080) / 2, 590, 1080, 90] };
    }
    if (shape === "tall") {
        const out = { clock: [40, 30, 640, 100], menu: [180, 142, 500, 72], sound: [40, 232, 640, 90] };
        column(out, ids, 40, 340, 640, H - 380, style === "paper" ? 1 : 2, 16, paged);
        return out;
    }
    if (shape === "deck") {
        const out = { clock: [32, 24, 420, 96], menu: [W - 832, 32, 800, 72], sound: [32, H - 142, W - 64, 110] };
        column(out, ids, 32, 140, W - 64, H - 304, columns(3), 16, paged);
        return out;
    }
    if (style === "cockpit") {
        const x = 588, w = W - x - 24;
        const out = { clock: [x, 20, w - 500, 110], menu: [W - 504, 36, 480, 72], sound: [x, H - 112, w, 90] };
        column(out, ids.filter(id => id === "cpu" || id === "gpu"), 24, 24, 540, H - 48, 1, 16);
        const others = ids.filter(id => id !== "cpu" && id !== "gpu");
        // The two dials stand apart, so they are not counted.
        const fewer = count - (ids.length - others.length);
        column(out, others, x, 150, w, H - 282, fewer < 4 ? Math.max(1, fewer) : Math.min(4, Math.ceil(fewer / 2)), 16, paged);
        return out;
    }
    if (style === "paper") {
        const x = 556, w = W - x - 48;
        const out = { clock: [48, 56, 420, 320], menu: [20, H - 112, 450, 72], sound: [x, H - 130, w, 90] };
        column(out, ids, x, 20, w, H - 170, columns(4), 16, paged);
        return out;
    }
    const out = { clock: [40, 30, 340, 100], menu: [W - 520, 42, 480, 72], sound: [420, 33, W - 980, 90] };
    column(out, ids, 40, 150, W - 80, H - 190, columns(5), 16, paged);
    return out;
}

// Nothing but a big clock and the music, for when nothing else is going on. No tiles.
function ambient(shape, W, H) {
    if (shape === "tall")
        return { menu: [180, 60, 500, 72], clock: [40, 240, 640, 500], art: [40, 840, 640, 640],
                 title: [40, 1530, 640, 160], seek: [40, 1720, 640, 80], transport: [40, 1840, 640, 132],
                 sound: [40, 2010, 640, 90] };
    if (shape === "deck")
        return { menu: [W - 832, 32, 800, 72], clock: [60, 130, W - 120, 380], art: [60, 560, 380, 380],
                 title: [500, 560, W - 560, 160], transport: [500, 730, W - 560, 132],
                 seek: [500, 880, W - 560, 70] };
    return { menu: [W - 832, 24, 800, 72], clock: [80, 110, 1080, 440], sound: [80, 590, 1080, 90],
             art: [1300, 130, 440, 440], title: [1800, 140, W - 1880, 220],
             transport: [1800, 400, W - 1880, 132], seek: [1300, 600, W - 1380, 80] };
}

function rects(style, shape, W, H, ids, paged, music) {
    if (!music)
        return quiet(style, shape, W, H, ids, paged);
    if (style === "ambient")
        return ambient(shape, W, H);
    if (shape === "tall")
        return tall(style, W, H, ids, paged);
    if (shape === "deck")
        return deck(W, H, ids, paged);
    return ({ aurora: aurora, cockpit: cockpit, paper: paper })[style](W, H, ids, paged);
}

// What a tile or widget is called where the user picks it.
var names = { media: "Media", clock: "Clock", game: "Game", actions: "Quick actions", obs: "OBS",
    batteries: "Batteries", notifications: "Notifications", processes: "Top programs",
    calendar: "Calendar", spectrum: "Visualiser", clocks: "World clocks", todo: "To-do list",
    photos: "Photo frame", updates: "System updates", sounds: "Sound board", notes: "Notes",
    home: "Home Assistant", friends: "Steam friends", rgb: "RGB lights",
    shortcuts: "Shortcuts", shortcuts2: "Shortcuts 2", shortcuts3: "Shortcuts 3",
    audio: "Audio devices", downloads: "Downloads", power: "Power", drives: "Storage",
    brightness: "Screen brightness", remote: "Keyboard and touchpad",
    twitch: "Twitch", watch: "Twitch viewer" };

function tileName(id, readings) {
    return names[id] ?? (id.startsWith("plugin-") ? id.slice(7) : readings[id]?.name ?? id);
}
