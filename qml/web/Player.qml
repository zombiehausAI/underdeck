import QtQuick
import QtWebEngine

// Twitch's own player, which is the only one its terms allow. Nothing is drawn over it.
Page {
    id: player

    required property string channel // letters, figures and underlines only
    property bool sound: false

    // Twitch wants to know which site carries its player.
    readonly property string home: "https://underdeck.app/"

    function show() {
        if (channel === "")
            return;
        loadHtml(`<!DOCTYPE html><body style="margin:0;background:#000;overflow:hidden">
<div id="player"></div>
<script src="https://player.twitch.tv/js/embed/v1.js"></script>
<script>new Twitch.Player("player", {channel: ${JSON.stringify(channel)}, width: "100%", height: "100%",
autoplay: true, muted: ${!sound}, parent: ["underdeck.app"]});</script>
<style>#player, #player iframe { width: 100vw; height: 100vh; }</style></body>`, home);
    }

    // A link in the player must not turn this into a browser.
    onNavigationRequested: request => {
        const url = String(request.url);
        if (request.isMainFrame && !url.startsWith(home) && !url.startsWith("data:"))
            request.reject();
    }
    onChannelChanged: show()
    onSoundChanged: show()
    Component.onCompleted: show()
}
