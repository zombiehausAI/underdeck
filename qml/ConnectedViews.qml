import QtQuick

// What those tiles open.
Item {
    id: views

    required property Theme theme

    function open(kind) {
        if (kind === "notes")
            notePad.show();
        else if (kind === "home" && homeAssistant.connected)
            devices.visible = true;
        else if (kind === "rgb") {
            rgb.look();
            lights.visible = true;
        } else if (kind === "home")
            homeAsk.show();
        else if (friends.connected)
            friendView.visible = true;
        else
            steamAsk.show();
    }

    NotesSheet {
        id: notePad

        theme: views.theme
    }

    ConnectSheet {
        id: homeAsk

        theme: views.theme
        title: "Home Assistant"
        question: "Home Assistant: its address, and a long-lived access token from your profile there."
        fields: [{ label: "Address", secret: false }, { label: "Token", secret: true }]
        accept: values => homeAssistant.connectTo(values[0], values[1])
    }

    ConnectSheet {
        id: steamAsk

        theme: views.theme
        title: "Steam friends"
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

    PickList {
        id: lights

        theme: views.theme
        anchors.fill: parent
        model: rgb.choices.length ? rgb.choices
            : [{ name: "", label: rgb.status || "Asking OpenRGB…", current: false }]
        onPicked: name => rgb.choose(name)
    }

    FriendsView {
        id: friendView

        theme: views.theme
        anchors.fill: parent
    }
}
