import QtQuick

// The system volume and one fader for each program making sound.
Rectangle {
    id: mixer

    required property Theme theme

    visible: false
    color: "#0b0c12"

    MouseArea { anchors.fill: parent }

    Fader {
        id: whole

        x: 24
        y: 120
        width: 180
        height: parent.height - 144
        theme: mixer.theme
        name: "Everything"
        muted: volume.muted
        value: Math.min(1, volume.level)
        reading: Math.round(position * 100) + " %"
        onMoved: to => volume.setLevel(to)
        onMuteTapped: volume.toggleMute()
    }

    ListView {
        anchors.left: whole.right
        anchors.right: parent.right
        anchors.top: whole.top
        anchors.bottom: whole.bottom
        anchors.leftMargin: 36
        anchors.rightMargin: 24
        orientation: ListView.Horizontal
        spacing: 12
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        model: appVolumes.names

        delegate: Fader {
            required property string modelData
            readonly property var app: appVolumes.state[modelData] ?? ({})

            theme: mixer.theme
            name: modelData
            width: 180
            height: ListView.view.height
            muted: app.muted === true
            value: Math.min(1, app.level ?? 0)
            reading: Math.round(position * 100) + " %"
            onMoved: to => appVolumes.setLevel(modelData, to)
            onMuteTapped: appVolumes.toggleMute(modelData)
        }
    }

    Label {
        theme: mixer.theme
        visible: appVolumes.names.length === 0
        anchors.centerIn: parent
        text: "No program is making sound."
        color: "#f4f4f6"
        opacity: 1
        font.pixelSize: 36 * look.textScale
    }

    Label {
        x: 24
        y: 48
        theme: mixer.theme
        text: "Volume"
        color: "#f4f4f6"
        opacity: 1
        font.pixelSize: 36 * look.textScale
    }

    Choice {
        anchors.right: parent.right
        anchors.rightMargin: 24
        y: 24
        theme: mixer.theme
        label: "Close"
        onTapped: mixer.visible = false
    }
}
