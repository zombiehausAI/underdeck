import QtQuick

// A code to enter on Twitch's own site. No password is typed here.
Column {
    id: signIn

    required property Theme theme
    property string why: "Sign in to see your chat and run your stream from here."

    spacing: 24

    component Words: Text {
        width: signIn.width
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        textFormat: Text.PlainText
        color: "#f4f4f6"
        font.family: signIn.theme.font
        font.pixelSize: 28 * look.textScale
    }

    Words {
        text: twitch.state === "unset" ? "Twitch is not set up in this build yet."
            : twitch.state === "code" ? "On any device, open " + twitch.url + " and enter this code:"
            : signIn.why
    }

    Words {
        visible: twitch.state === "code"
        text: twitch.code
        font.pixelSize: 84 * look.textScale
        font.weight: Font.Bold
        font.letterSpacing: 8
    }

    Words {
        visible: twitch.problem !== "" && twitch.state === "out"
        text: twitch.problem
        color: signIn.theme.warning
    }

    Row {
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: 16

        Choice {
            theme: signIn.theme
            visible: twitch.state === "out"
            label: "Get a code"
            on: true
            onTapped: twitch.signIn()
        }

        Choice {
            theme: signIn.theme
            visible: twitch.state === "code"
            label: "Open the page on this computer"
            onTapped: Qt.openUrlExternally(twitch.url)
        }

        Choice {
            theme: signIn.theme
            visible: twitch.state === "code"
            label: "Start over"
            onTapped: twitch.signOut()
        }
    }
}
