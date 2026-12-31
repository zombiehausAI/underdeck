import QtQuick

// What those tiles open.
Item {
    id: views

    required property Theme theme

    function typeIn(window) {
        calendar.openingWindow(); // the same move to the main screen
        window.show();
    }

    function open(kind) {
        if (kind === "notes")
            typeIn(notePad);
        else if (kind === "home" && homeAssistant.connected)
            devices.visible = true;
        else if (kind === "home")
            typeIn(homeAsk);
        else if (friends.connected)
            friendView.visible = true;
        else
            typeIn(steamAsk);
    }

    NotesWindow {
        id: notePad

        theme: views.theme
    }

    ConnectWindow {
        id: homeAsk

        theme: views.theme
        question: "Home Assistant: its address, and a long-lived access token from your profile there."
        fields: [{ label: "Address", secret: false }, { label: "Token", secret: true }]
        accept: values => homeAssistant.connectTo(values[0], values[1])
    }

    ConnectWindow {
        id: steamAsk

        theme: views.theme
        question: "Your Steam Web API key, from steamcommunity.com/dev/apikey."
        fields: [{ label: "Key", secret: true }]
        accept: values => friends.connectWith(values[0])
    }

    PickList {
        id: devices

        theme: views.theme
        anchors.fill: parent
        model: homeAssistant.choices.concat([{ name: "", label: "Disconnect from Home Assistant", current: false }])
        onPicked: name => name ? homeAssistant.toggle(name) : homeAssistant.forget()
    }

    FriendsView {
        id: friendView

        theme: views.theme
        anchors.fill: parent
    }
}
