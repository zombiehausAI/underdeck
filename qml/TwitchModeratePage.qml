import QtQuick

// Held messages, unban requests, bans, blocked words and who is who.
TwitchColumns {
    id: page

    required property Theme theme
    required property var form
    property string people: "Watching" // or "VIPs" or "Moderators"
    onVisibleChanged: {
        if (!twitch.own)
            people = "Watching";
    }
    readonly property var listed: people === "VIPs" ? twitch.mods.vips
        : people === "Moderators" ? twitch.mods.moderators : twitch.mods.chatters

    count: twitch.own ? 5 : 4

    component Panel_: TwitchList {
        theme: page.theme
        width: page.cellWidth
        height: page.cellHeight
    }

    Panel_ {
        title: "Held by AutoMod"
        empty: "Nothing is held"
        rows: twitch.mods.held.map(m => ({ name: m.name, detail: m.detail, actions: ["Allow", "Deny"] }))
        onPicked: (row, action) => twitch.mods.review(twitch.mods.held[row].id, action === "Allow")
    }

    Panel_ {
        title: "Unban requests"
        empty: "Nobody is asking"
        careful: ["Unban"]
        rows: twitch.mods.requests.map(r => ({ name: r.name, detail: r.detail, actions: ["Unban", "Turn down"] }))
        onPicked: (row, action) => twitch.mods.decide(twitch.mods.requests[row].id, action === "Unban")
    }

    Panel_ {
        title: "Banned"
        visible: twitch.own // only the owner may read the list
        empty: "Nobody is banned"
        careful: ["Unban"]
        rows: twitch.mods.banned.map(b => ({ name: b.name, detail: b.detail, actions: ["Unban"] }))
        onPicked: row => twitch.mods.unban(twitch.mods.banned[row].id)
    }

    Panel_ {
        title: "Blocked words"
        empty: "No blocked words"
        buttons: ["Block a word"]
        rows: twitch.mods.terms.map(t => ({ name: t.name, actions: ["Remove"] }))
        onPicked: row => twitch.mods.removeTerm(twitch.mods.terms[row].id)
        onPressed: page.form.open("Block a word", ["Word or phrase"], [], "Block", values => {
            if (values[0].length < 2)
                return false;
            twitch.mods.addTerm(values[0]);
            return true;
        })
    }

    Panel_ {
        title: page.people
        empty: "Nobody here"
        buttons: !twitch.own ? [] : ["Watching", "VIPs", "Moderators"].filter(p => p !== page.people)
            .concat(page.people === "Watching" ? [] : ["Add"])
        careful: ["Remove", "Ban"]
        rows: page.listed.map(p => ({ name: p.name, actions: page.people === "Watching"
            ? ["Warn", "Ban", "Shoutout"] : ["Remove"] }))
        onPicked: (row, action) => {
            const who = page.listed[row];
            if (action === "Remove") {
                twitch.mods.removeRole(page.people === "VIPs" ? "vips" : "moderators", who.id);
            } else if (action === "Ban") {
                twitch.timeout(who.id, 0);
            } else if (action === "Shoutout") {
                twitch.shoutout(who.id);
            } else {
                page.form.open("Warn " + who.name, ["Why?"], [], "Warn", values => {
                    if (values[0] === "")
                        return false;
                    twitch.mods.warn(who.id, values[0]);
                    return true;
                });
            }
        }
        onPressed: label => {
            if (label !== "Add") {
                page.people = label;
                return;
            }
            const role = page.people === "VIPs" ? "vips" : "moderators";
            page.form.open("Add to " + page.people, ["Channel name"], [], "Add", values => {
                if (values[0] === "")
                    return false;
                twitch.mods.addRole(role, values[0]);
                return true;
            });
        }
    }
}
