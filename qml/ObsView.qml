import QtQuick
import QtQuick.Layouts

// The whole of OBS on one screen: outputs, preview, scenes, sources and the audio mixer.
Rectangle {
    id: view

    required property Theme theme
    required property bool wide
    signal pickReplay()

    visible: false
    color: "#0b0c12"
    // OBS is only asked for pictures, figures and levels while someone is looking.
    onVisibleChanged: {
        obsStudio.watching = visible;
        obsMixer.watching = visible;
    }

    MouseArea { anchors.fill: parent }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 20

        ObsBar {
            Layout.fillWidth: true
            theme: view.theme
            wide: view.wide
            onPickReplay: view.pickReplay()
            onClose: view.visible = false
        }

        Label {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: !obs.connected
            theme: view.theme
            text: obs.help || "Waiting for OBS to be started."
            color: "#f4f4f6"
            opacity: 1
            font.pixelSize: 36 * look.textScale
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }

        GridLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: obs.connected
            columns: view.wide ? 4 : 1
            columnSpacing: 24
            rowSpacing: 24

            ObsPreview {
                Layout.preferredWidth: view.wide ? 820 : -1
                Layout.preferredHeight: view.wide ? -1 : 620
                Layout.fillWidth: !view.wide
                Layout.fillHeight: view.wide
                theme: view.theme
                onPickTransition: transitions.visible = true
                onPickProfile: profiles.visible = true
                onPickCollection: collections.visible = true
            }

            ObsList {
                Layout.preferredWidth: view.wide ? 340 : -1
                Layout.fillWidth: !view.wide
                Layout.fillHeight: true
                theme: view.theme
                title: obsStudio.studioMode ? "Scenes · tap to line up" : "Scenes"
                model: obs.scenes.map(scene => ({ label: scene.name, value: scene.name,
                    on: scene.name === (obsStudio.studioMode ? obsStudio.previewScene : obs.scene),
                    live: obsStudio.studioMode && scene.current }))
                onPicked: value => obsStudio.pickScene(value)
            }

            ObsList {
                Layout.preferredWidth: view.wide ? 380 : -1
                Layout.fillWidth: !view.wide
                Layout.fillHeight: true
                theme: view.theme
                title: "Sources · tap to show or hide"
                model: obsStudio.sources.map(source => ({ label: source.name, value: source.id,
                    on: source.shown, live: false, was: source.shown }))
                onPicked: (value, was) => obsStudio.showSource(value, !was)
            }

            ObsMixerPanel {
                Layout.fillWidth: true
                Layout.fillHeight: true
                theme: view.theme
            }
        }
    }

    PickList {
        id: transitions

        theme: view.theme
        anchors.fill: parent
        model: obsStudio.transitions
        onPicked: name => obsStudio.setTransition(name)
    }

    PickList {
        id: profiles

        theme: view.theme
        anchors.fill: parent
        model: obsStudio.profiles
        onPicked: name => obsStudio.setProfile(name)
    }

    PickList {
        id: collections

        theme: view.theme
        anchors.fill: parent
        model: obsStudio.collections
        onPicked: name => obsStudio.setCollection(name)
    }
}
