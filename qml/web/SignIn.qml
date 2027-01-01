import QtQuick
import QtWebEngine

// Twitch's own sign-in page, for the player: what is typed goes to Twitch and nowhere else.
Page {
    url: "https://www.twitch.tv/login"

    onNavigationRequested: request => {
        if (request.isMainFrame && !/^https:\/\/([a-z0-9-]+\.)*twitch\.tv\//.test(String(request.url)))
            request.reject();
    }
    // The dashboard takes the keyboard only while this is up.
    Component.onCompleted: typing.hold()
    Component.onDestruction: typing.release()
}
