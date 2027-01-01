import QtQuick
import QtWebEngine

// A web view with the kept profile. It asks for nothing and opens no windows.
WebEngineView {
    id: page

    Component {
        id: maker

        Kept {}
    }

    // One profile for all of them; the first makes it.
    profile: {
        if (!webEngine.profile())
            webEngine.setProfile(maker.createObject(webEngine));
        return webEngine.profile();
    }
    backgroundColor: "black"
    settings.playbackRequiresUserGesture: false
    onContextMenuRequested: request => request.accepted = true
}
