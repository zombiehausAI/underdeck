import QtQuick

// Speakers on one side, microphones and how loud you are on the other. One tap switches.
Rectangle {
    id: view

    required property Theme theme

    visible: false
    color: "#0b0c12"
    // The microphone is listened to only while this is showing.
    onVisibleChanged: mic.watch(visible)

    MouseArea { anchors.fill: parent }

    Choice {
        anchors.right: parent.right
        anchors.rightMargin: 24
        y: 24
        theme: view.theme
        label: "Close"
        onTapped: view.visible = false
    }

    component Devices: Item {
        id: side

        property string title
        property var model
        signal picked(string name)

        y: 24
        width: (view.width - 72) / 2
        height: view.height - 48

        Label {
            theme: view.theme
            y: 16
            text: side.title
            color: "#f4f4f6"
            opacity: 1
            font.pixelSize: 36 * look.textScale
        }

        ListView {
            anchors.fill: parent
            anchors.topMargin: 120
            spacing: 10
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: side.model

            delegate: Choice {
                required property var modelData

                theme: view.theme
                width: ListView.view.width
                label: modelData.label
                on: modelData.current
                onTapped: side.picked(modelData.name)
            }
        }
    }

    Devices {
        x: 24
        title: "Speakers"
        model: volume.outputs
        onPicked: name => volume.setOutput(name)
    }

    Devices {
        x: width + 48
        title: "Microphone"
        model: volume.inputs
        onPicked: name => volume.setInput(name)

        Rectangle {
            y: 90
            width: parent.width
            height: 14
            radius: 7
            color: "#2a2d37"

            Rectangle {
                width: parent.width * mic.level
                height: parent.height
                radius: 7
                color: volume.micMuted ? "#6b6e7a" : view.theme.accent
            }
        }
    }

    Choice {
        anchors.right: parent.right
        anchors.rightMargin: 180
        y: 24
        visible: volume.micReady
        theme: view.theme
        label: volume.micMuted ? "Microphone is off" : "Mute microphone"
        on: volume.micMuted
        onTapped: volume.toggleMic()
    }
}
