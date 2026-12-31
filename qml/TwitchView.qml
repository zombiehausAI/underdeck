import QtQuick

// The whole channel: chat on one side, what happened and what can be done on the other.
Rectangle {
    id: view

    required property Theme theme
    readonly property bool wide: width >= height
    readonly property bool roomy: width >= 2000 // for the tabs beside the name
    property double now: Date.now()
    property string tab: "Live"

    function choose(name) {
        tab = name;
        const part = ({ Engage: twitch.engage, Moderate: twitch.mods, Channel: twitch.extras })[name];
        if (part)
            part.load();
    }

    function open() {
        visible = true;
        choose(tab);
        chat.latest();
    }

    function lasted() {
        const s = Math.max(0, Math.floor((now - twitch.started) / 1000));
        const two = n => String(n).padStart(2, "0");
        return Math.floor(s / 3600) + ":" + two(Math.floor(s / 60) % 60) + ":" + two(s % 60);
    }

    visible: false
    color: "#0b0c12"

    MouseArea { anchors.fill: parent }

    Timer {
        interval: 1000
        running: view.visible && twitch.live
        repeat: true
        triggeredOnStart: true
        onTriggered: view.now = Date.now()
    }

    Column {
        x: 24
        y: 14
        width: (view.roomy ? tabs.x : buttons.x) - 48

        Label {
            theme: view.theme
            width: parent.width
            text: twitch.state !== "in" ? "Twitch"
                : twitch.channelName + (twitch.own ? "" : " (moderating)") + (twitch.live ? "  •  Live " + view.lasted() + "  •  " + twitch.viewers + " watching"
                                             : "  •  Offline")
            color: "#f4f4f6"
            opacity: 1
            font.pixelSize: 32 * look.textScale
        }

        Label {
            theme: view.theme
            width: parent.width
            text: twitch.note || [twitch.category, twitch.title].filter(part => part !== "").join("  —  ")
            color: twitch.note ? view.theme.warning : "#a9abb6"
            opacity: 1
            font.pixelSize: 22 * look.textScale
        }
    }

    Row {
        id: buttons

        anchors.right: parent.right
        anchors.rightMargin: 24
        y: 16
        spacing: 12

        Choice {
            theme: view.theme
            label: "Channel: " + twitch.channelName
            visible: twitch.state === "in" && twitch.channels.length > 1 && view.wide
            onTapped: moderated.visible = true
        }

        Choice {
            theme: view.theme
            label: "Sign out"
            visible: twitch.state === "in"
            onTapped: twitch.signOut()
        }

        Choice {
            theme: view.theme
            label: "Close"
            onTapped: view.visible = false
        }
    }

    Row {
        id: tabs

        x: (view.width - width) / 2
        y: view.roomy ? 16 : 104
        spacing: 8
        visible: twitch.state === "in"

        Repeater {
            model: twitch.own ? ["Live", "Engage", "Moderate", "Channel"] : ["Live", "Moderate"]

            Choice {
                required property string modelData

                theme: view.theme
                label: modelData
                on: view.tab === modelData
                onTapped: view.choose(modelData)
            }
        }
    }

    TwitchSignIn {
        anchors.centerIn: parent
        width: Math.min(1100, parent.width - 48)
        visible: twitch.state !== "in"
        theme: view.theme
    }

    Item {
        id: body

        anchors.fill: parent
        anchors.margins: 18
        anchors.topMargin: view.roomy ? 104 : 192
        visible: twitch.state === "in" && view.tab === "Live"

        TwitchLines {
            id: chat

            theme: view.theme
            width: view.wide ? body.width * 0.45 : body.width
            height: (view.wide ? body.height : body.height * 0.45) - say.height - 10
            onPicked: (message, user, name, words) => person.open(message, user, name, words)
        }

        Choice {
            id: say

            theme: view.theme
            anchors.top: chat.bottom
            anchors.topMargin: 10
            width: chat.width
            label: "Say something in chat"
            onTapped: saying.show()
        }

        Rectangle {
            id: alerts

            x: view.wide ? chat.width + 14 : 0
            y: view.wide ? 0 : body.height * 0.45 + 14
            width: view.wide ? body.width * 0.23 : body.width
            height: view.wide ? body.height : body.height * 0.2
            radius: 18
            color: "#14161f"
            clip: true

            Label {
                theme: view.theme
                anchors.centerIn: parent
                visible: twitch.alerts.length === 0
                text: "Follows, subs and raids"
                color: "#777a85"
                opacity: 1
                font.pixelSize: 24 * look.textScale
            }

            ListView {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 12
                boundsBehavior: Flickable.StopAtBounds
                model: twitch.alerts

                delegate: Text {
                    required property var modelData

                    width: ListView.view.width
                    text: modelData.at + "  " + modelData.text
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                    color: "#f4f4f6"
                    font.family: view.theme.font
                    font.pixelSize: 22 * look.textScale
                }
            }
        }

        TwitchControls {
            theme: view.theme
            x: view.wide ? alerts.x + alerts.width + 14 : 0
            y: view.wide ? 0 : alerts.y + alerts.height + 14
            width: body.width - x
            height: body.height - y
            onAsk: what => ({ title: retitling, category: searching, announce: announcing, raid: raiding })[what].show()
        }
    }

    TwitchEngagePage {
        anchors.fill: body
        visible: twitch.state === "in" && view.tab === "Engage"
        theme: view.theme
        wide: view.wide
        form: asking
    }

    TwitchModeratePage {
        anchors.fill: body
        visible: twitch.state === "in" && view.tab === "Moderate"
        theme: view.theme
        wide: view.wide
        form: asking
    }

    TwitchChannelPage {
        anchors.fill: body
        visible: twitch.state === "in" && view.tab === "Channel"
        theme: view.theme
        wide: view.wide
        form: asking
    }

    FormSheet {
        id: asking

        theme: view.theme
    }

    TwitchPerson {
        id: person

        theme: view.theme
    }

    component Question: AskSheet {
        theme: view.theme
        complaint: "Type something first."
    }

    Question {
        id: saying

        title: "Chat"
        question: "What do you want to say?"
        acceptLabel: "Send"
        accept: text => text.trim() !== "" && (twitch.say(text), true)
    }
    Question {
        id: announcing

        title: "Announcement"
        question: "What should chat be told?"
        acceptLabel: "Announce"
        accept: text => text.trim() !== "" && (twitch.announce(text), true)
    }
    Question {
        id: retitling

        title: "Stream title"
        question: "What is the stream called?"
        acceptLabel: "Change"
        accept: text => text.trim() !== "" && (twitch.setTitle(text), true)
    }
    Question {
        id: raiding

        title: "Raid"
        question: "Whose channel?"
        acceptLabel: "Raid"
        accept: text => text.trim() !== "" && (twitch.raid(text), true)
    }
    Question {
        id: searching

        title: "Category"
        question: "Search for a game or category"
        acceptLabel: "Search"
        accept: text => text.trim() !== "" && (twitch.findCategory(text), true)
    }

    Connections {
        target: twitch
        function onFoundChanged() {
            if (view.visible && twitch.categories.length > 0)
                found.visible = true;
        }
    }

    PickList {
        id: moderated

        theme: view.theme
        anchors.fill: parent
        model: twitch.channels.map(one => ({ name: one.id, label: one.name, current: one.current }))
        onPicked: id => {
            twitch.choose(id);
            view.choose(twitch.own || view.tab === "Moderate" ? view.tab : "Live");
        }
    }

    PickList {
        id: found

        theme: view.theme
        anchors.fill: parent
        model: twitch.categories.map(one => ({ name: one.id, label: one.name, current: one.name === twitch.category }))
        onPicked: name => twitch.setCategory(name)
    }
}
