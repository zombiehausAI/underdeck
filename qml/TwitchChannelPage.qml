import QtQuick

// Ads, chat rules, goals and tags.
TwitchColumns {
    id: page

    required property Theme theme
    required property var form
    property double now: Date.now()

    readonly property var rules: twitch.extras.chatRules
    // label, value
    readonly property var offers: ({
        slow: [["Off", 0], ["10 s", 10], ["30 s", 30], ["2 min", 120]],
        followers: [["Off", 0], ["10 min", 10], ["1 day", 1440], ["1 week", 10080]],
        delay: [["Off", 0], ["2 s", 2], ["4 s", 4], ["6 s", 6]],
        unique: [["Off", 0], ["On", 1]]
    })
    readonly property var names: [["slow", "Slow mode", " s between messages"],
        ["followers", "Followers only", " min of following"], ["delay", "Chat delay", " s delay"],
        ["unique", "Unique messages only", ""]]

    function countdown() {
        const s = Math.round((twitch.extras.nextAd - now) / 1000);
        return s > 0 ? "Next ad in " + Math.floor(s / 60) + " min " + (s % 60) + " s" : "No ad is due";
    }

    count: 5

    Timer {
        interval: 1000
        running: page.visible && twitch.extras.nextAd > 0
        repeat: true
        triggeredOnStart: true
        onTriggered: page.now = Date.now()
    }

    TwitchList {
        theme: page.theme
        width: page.cellWidth
        height: page.cellHeight
        title: "Ads"
        careful: ["30 s", "60 s", "90 s", "3 min"]
        rows: [{ name: page.countdown(), detail: twitch.extras.snoozes + " snoozes left",
                 actions: twitch.extras.snoozes > 0 ? ["Snooze 5 min"] : [] },
               { name: "Run an ad now", actions: ["30 s", "60 s", "90 s", "3 min"] }]
        onPicked: (row, action) => {
            if (row === 0)
                twitch.extras.snooze();
            else
                twitch.extras.runAd({ "30 s": 30, "60 s": 60, "90 s": 90, "3 min": 180 }[action]);
        }
    }

    TwitchList {
        theme: page.theme
        width: page.cellWidth
        height: page.cellHeight
        title: "Schedule"
        empty: "Nothing is scheduled"
        buttons: ["Add weekly"].concat(twitch.extras.away ? ["End vacation"] : ["Away 1 week", "Away 2 weeks"])
        careful: ["Remove", "Away 1 week", "Away 2 weeks"]
        rows: twitch.extras.schedule.map(s => ({ name: s.name, detail: s.detail,
                                                 actions: [s.off ? "Back on" : "Call off", "Remove"] }))
        onPicked: (row, action) => {
            const slot = twitch.extras.schedule[row];
            if (action === "Remove")
                twitch.extras.removeSlot(slot.id);
            else
                twitch.extras.skipSlot(slot.id, action === "Call off");
        }
        onPressed: label => {
            if (label !== "Add weekly") {
                twitch.extras.setAway(label === "End vacation" ? 0 : label === "Away 1 week" ? 7 : 14);
                return;
            }
            page.form.open("Weekly stream", ["Title", "First day, as 2026-12-31", "Start time, as 19:30"],
                [{ label: "1 h", value: 60 }, { label: "2 h", value: 120 }, { label: "3 h", value: 180 },
                 { label: "4 h", value: 240 }], "Add",
                (values, minutes) => twitch.extras.addSlot(values[0], values[1], values[2], minutes));
        }
    }

    TwitchList {
        theme: page.theme
        width: page.cellWidth
        height: page.cellHeight
        title: "Chat rules"
        careful: ["Clear chat"]
        rows: page.names.map(n => ({
            name: n[1],
            detail: !page.rules[n[0]] ? "Off" : n[0] === "unique" ? "On" : page.rules[n[0]] + n[2],
            actions: page.offers[n[0]].map(o => o[0])
        })).concat([{ name: "Everything said so far", actions: ["Clear chat"] }])
        onPicked: (row, action) => {
            if (row >= page.names.length) {
                twitch.mods.clearChat();
                return;
            }
            const rule = page.names[row][0];
            twitch.extras.setRule(rule, page.offers[rule].find(o => o[0] === action)[1]);
        }
    }

    TwitchList {
        theme: page.theme
        width: page.cellWidth
        height: page.cellHeight
        title: "Goals"
        empty: "No goals. They are made on Twitch."
        rows: twitch.extras.goals
    }

    TwitchList {
        theme: page.theme
        width: page.cellWidth
        height: page.cellHeight
        title: "Tags"
        empty: "No tags"
        buttons: ["Change tags"]
        rows: twitch.extras.tags.map(t => ({ name: t }))
        onPressed: page.form.open("Tags", ["Up to ten, separated by spaces"], [], "Change", values => {
            twitch.extras.setTags(values[0]);
            return true;
        })
    }
}
