import QtQuick

// One tap for "that was good": a Twitch clip while live, and OBS's replay buffer while it runs.
QtObject {
    readonly property bool possible: twitch.live || obs.replaying

    function take() {
        if (twitch.live)
            twitch.clip();
        if (obs.replaying)
            obs.saveClip();
    }
}
