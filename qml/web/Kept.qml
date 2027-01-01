import QtQuick
import QtWebEngine

// The browser's own cookies and storage, kept between starts so that a sign-in lasts.
WebEngineProfile {
    storageName: "twitch"
    persistentCookiesPolicy: WebEngineProfile.ForcePersistentCookies
    // Set here, after the name: a profile cannot go to disk without one.
    Component.onCompleted: offTheRecord = false
}
