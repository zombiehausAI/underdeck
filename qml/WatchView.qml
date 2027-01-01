import QtQuick

// A Twitch channel on the whole screen, with its chat and the people to choose from beside it.
Rectangle {
    id: view

    required property Theme theme
    readonly property var watch: twitch.watch
    readonly property bool wide: width >= height
    property string tab: "Following"
    property bool signingIn: false

    function open() {
        visible = true;
        tab = watch.login ? "Chat" : "Following";
        watch.refresh();
        chat.latest();
    }

    function close() {
        signingIn = false;
        visible = false;
    }

    visible: false
    color: "#0b0c12"
    onVisibleChanged: watch.listen(visible)

    MouseArea { anchors.fill: parent }

    Timer {
        interval: 60000
        running: view.visible
        repeat: true
        onTriggered: view.watch.refresh()
    }

    WatchScreen {
        id: screen

        theme: view.theme
        width: view.wide ? Math.min(view.height * 16 / 9, view.width - 720) : view.width
        height: view.wide ? view.height : view.width * 9 / 16
        playing: view.visible
        signingIn: view.signingIn
    }

    Item {
        id: panel

        x: view.wide ? screen.width + 18 : 18
        y: view.wide ? 16 : screen.height + 18
        width: view.width - x - 18
        height: view.height - y - 16

        Text {
            id: heading

            width: parent.width - shut.width - 16
            height: 72
            verticalAlignment: Text.AlignVCenter
            textFormat: Text.PlainText
            elide: Text.ElideRight
            text: view.watch.login ? view.watch.name : "Twitch viewer"
            color: "#f4f4f6"
            font.family: view.theme.font
            font.pixelSize: 32 * look.textScale
            font.weight: Font.Bold
        }

        Choice {
            id: shut

            theme: view.theme
            anchors.right: parent.right
            label: "Close"
            onTapped: view.close()
        }

        Row {
            id: tabs

            y: 84
            spacing: 8
            visible: !view.signingIn

            Repeater {
                model: ["Following", "Chat", "Options"]

                Choice {
                    required property string modelData

                    theme: view.theme
                    label: modelData
                    on: view.tab === modelData
                    onTapped: view.tab = modelData
                }
            }
        }

        Column {
            y: 96
            width: parent.width
            spacing: 20
            visible: view.signingIn

            Text {
                width: parent.width
                wrapMode: Text.Wrap
                color: "#a9abb6"
                font.family: view.theme.font
                font.pixelSize: 24 * look.textScale
                text: "This signs the video player in, so your subscriptions and Turbo count there. "
                    + "Use your keyboard: what you type goes to Twitch and nowhere else."
            }

            Choice {
                theme: view.theme
                label: "Done"
                on: true
                onTapped: view.signingIn = false
            }
        }

        Item {
            id: body

            y: 174
            width: parent.width
            height: parent.height - y
            visible: !view.signingIn

            TwitchSignIn {
                anchors.centerIn: parent
                width: parent.width
                theme: view.theme
                why: "Sign in to see who you follow and to chat."
                visible: twitch.state !== "in" && view.tab !== "Options"
            }

            Item {
                anchors.fill: parent
                visible: view.tab === "Following" && twitch.state === "in"

                WatchList {
                    theme: view.theme
                    width: parent.width
                    height: parent.height - other.height - 12
                    onChosen: view.tab = "Chat"
                }

                Column {
                    anchors.centerIn: parent
                    width: parent.width
                    spacing: 20
                    visible: view.watch.followState !== "ok" || view.watch.following.length === 0

                    Text {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.Wrap
                        color: "#a9abb6"
                        font.family: view.theme.font
                        font.pixelSize: 24 * look.textScale
                        text: ({ busy: "Looking…", ok: "Nobody you follow is live right now.",
                                 scope: "Sign in once more to see who you follow. It is a new permission.",
                                 failed: "Twitch did not answer." })[view.watch.followState] ?? ""
                    }

                    Choice {
                        theme: view.theme
                        anchors.horizontalCenter: parent.horizontalCenter
                        visible: view.watch.followState === "scope"
                        label: "Sign in again"
                        on: true
                        onTapped: {
                            twitch.signOut();
                            twitch.signIn();
                        }
                    }
                }

                Choice {
                    id: other

                    theme: view.theme
                    anchors.bottom: parent.bottom
                    width: parent.width
                    label: "Another channel"
                    onTapped: naming.show()
                }
            }

            Item {
                anchors.fill: parent
                visible: view.tab === "Chat" && twitch.state === "in"

                TwitchLines {
                    id: chat

                    theme: view.theme
                    model: view.watch.chat
                    width: parent.width
                    height: parent.height - say.height - 10
                }

                Text {
                    anchors.bottom: chat.bottom
                    anchors.bottomMargin: 8
                    x: 12
                    width: chat.width - 24
                    wrapMode: Text.Wrap
                    textFormat: Text.PlainText
                    text: view.watch.problem
                    color: view.theme.warning
                    font.family: view.theme.font
                    font.pixelSize: 22 * look.textScale
                }

                Choice {
                    id: say

                    theme: view.theme
                    anchors.bottom: parent.bottom
                    width: parent.width
                    enabled: view.watch.login !== ""
                    label: "Say something in chat"
                    onTapped: saying.show()
                }
            }

            Column {
                width: parent.width
                spacing: 12
                visible: view.tab === "Options"

                Choice {
                    theme: view.theme
                    width: parent.width
                    label: "Start with sound: " + (webEngine.sound ? "on" : "off")
                    onTapped: webEngine.sound = !webEngine.sound
                }

                Choice {
                    theme: view.theme
                    width: parent.width
                    label: "Stop while a game runs: " + (webEngine.stopInGames ? "on" : "off")
                    onTapped: webEngine.stopInGames = !webEngine.stopInGames
                }

                Choice {
                    theme: view.theme
                    width: parent.width
                    visible: webEngine.state === "ready"
                    label: "Sign in to the video player"
                    onTapped: view.signingIn = true
                }

                Choice {
                    theme: view.theme
                    width: parent.width
                    visible: webEngine.state === "ready" || webEngine.state === "restart"
                    label: "Remove the video player"
                    onTapped: webEngine.remove()
                }
            }
        }
    }

    component Question: AskSheet {
        theme: view.theme
        complaint: "Type something first."
    }

    Question {
        id: naming

        title: "Channel"
        question: "Whose channel do you want to watch?"
        acceptLabel: "Watch"
        accept: text => text.trim() !== "" && (view.watch.watch(text), view.tab = "Chat", true)
    }

    Question {
        id: saying

        title: "Chat"
        question: "What do you want to say?"
        acceptLabel: "Send"
        accept: text => text.trim() !== "" && (view.watch.say(text), true)
    }
}
