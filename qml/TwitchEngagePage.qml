import QtQuick

// Polls, predictions, rewards and the queue of what viewers have redeemed.
TwitchColumns {
    id: page

    required property Theme theme
    required property var form

    readonly property var poll: twitch.engage.poll
    readonly property var prediction: twitch.engage.prediction
    readonly property var lengths: [{ label: "1 min", value: 60 }, { label: "2 min", value: 120 },
                                    { label: "5 min", value: 300 }, { label: "10 min", value: 600 }]

    function results(vote) {
        return (vote.choices ?? []).map(c => ({ name: c.name, detail: c.detail, share: c.share }));
    }

    function filled(values) {
        return values[0] !== "" && values.slice(1).filter(v => v !== "").length >= 2;
    }

    TwitchList {
        theme: page.theme
        width: page.cellWidth
        height: page.cellHeight
        title: page.poll.title ? "Poll: " + page.poll.title : "Poll"
        empty: "No poll yet"
        buttons: page.poll.open ? ["End poll"] : ["New poll"]
        careful: ["End poll"]
        rows: page.results(page.poll)
        onPressed: label => {
            if (label === "End poll") {
                twitch.engage.endPoll();
                return;
            }
            page.form.open("New poll", ["Question", "First answer", "Second answer", "Third answer (optional)",
                                        "Fourth answer (optional)"], page.lengths, "Start", (values, seconds) => {
                if (!page.filled(values))
                    return false;
                twitch.engage.startPoll(values[0], values.slice(1), seconds);
                return true;
            });
        }
    }

    TwitchList {
        theme: page.theme
        width: page.cellWidth
        height: page.cellHeight
        title: page.prediction.title ? "Prediction: " + page.prediction.title : "Prediction"
        empty: "No prediction yet"
        buttons: page.prediction.status === "ACTIVE" ? ["Lock", "Refund all"]
            : page.prediction.status === "LOCKED" ? ["Refund all"] : ["New prediction"]
        careful: ["Refund all", "This won"]
        rows: page.results(page.prediction).map(row => Object.assign(row,
            { actions: page.prediction.open ? ["This won"] : [] }))
        onPicked: row => twitch.engage.resolvePrediction(page.prediction.choices[row].id)
        onPressed: label => {
            if (label === "Lock") {
                twitch.engage.lockPrediction();
            } else if (label === "Refund all") {
                twitch.engage.cancelPrediction();
            } else {
                page.form.open("New prediction", ["What will happen?", "First outcome", "Second outcome",
                                                  "Third outcome (optional)", "Fourth outcome (optional)"],
                               page.lengths, "Start", (values, seconds) => {
                    if (!page.filled(values))
                        return false;
                    twitch.engage.startPrediction(values[0], values.slice(1), seconds);
                    return true;
                });
            }
        }
    }

    TwitchList {
        theme: page.theme
        width: page.cellWidth
        height: page.cellHeight
        title: "Channel point rewards"
        empty: twitch.engage.problem || "No rewards yet"
        buttons: ["New reward"]
        careful: ["Delete"]
        // Twitch lets an app change only the rewards it made.
        rows: twitch.engage.rewards.map(r => ({
            name: r.title,
            detail: r.cost + " points" + (r.enabled ? "" : ", off") + (r.paused ? ", paused" : "")
                + (r.mine ? "" : " (change it on Twitch)"),
            actions: r.mine ? [r.enabled ? "Turn off" : "Turn on", r.paused ? "Resume" : "Pause", "Delete"] : []
        }))
        onPicked: (row, action) => {
            const reward = twitch.engage.rewards[row];
            if (action === "Delete")
                twitch.engage.deleteReward(reward.id);
            else if (action === "Turn off" || action === "Turn on")
                twitch.engage.setReward(reward.id, "is_enabled", action === "Turn on");
            else
                twitch.engage.setReward(reward.id, "is_paused", action === "Pause");
        }
        onPressed: page.form.open("New reward", ["Name", "Cost in points"], [], "Make", values => {
            const cost = parseInt(values[1], 10);
            if (values[0] === "" || !(cost > 0))
                return false;
            twitch.engage.createReward(values[0], cost);
            return true;
        })
    }

    TwitchList {
        theme: page.theme
        width: page.cellWidth
        height: page.cellHeight
        title: "Redeemed, waiting"
        empty: "Nothing is waiting. Only rewards made here are listed."
        careful: ["Refund"]
        rows: twitch.engage.redemptions.map(r => ({ name: r.user + ": " + r.title, detail: r.input,
                                                    actions: ["Done", "Refund"] }))
        onPicked: (row, action) => {
            const one = twitch.engage.redemptions[row];
            twitch.engage.settle(one.reward, one.id, action === "Done");
        }
    }
}
