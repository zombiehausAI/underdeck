import QtQuick
import QtQuick.Layouts

// The whole of OBS on one screen: outputs, preview, scenes, sources and the audio mixer.
Rectangle {
    id: view

    required property Theme theme
    required property bool wide
    signal pickReplay()
    property bool tools: false
    // Too narrow for four columns: the pictures go across the top.
    readonly property bool squat: wide && width < 2000

    visible: false
    color: "#0b0c12"
    // OBS is only asked for pictures, figures and levels while someone is looking.
    onVisibleChanged: {
        obsStudio.watching = visible;
        obsMixer.watching = visible;
        obsTools.watching = visible && tools;
    }

    onToolsChanged: {
        obsTools.watching = visible && tools;
        if (tools)
            obsShortcuts.load();
    }

    MouseArea { anchors.fill: parent }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 20

        ObsBar {
            id: bar

            Layout.fillWidth: true
            theme: view.theme
            wide: view.wide
            onPickReplay: view.pickReplay()
            onClose: view.visible = false
            tools: view.tools
            onToggleTools: view.tools = !view.tools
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

        // Keeps the bar at the top while the tools lie over the rest.
        Item {
            Layout.fillHeight: true
            visible: obs.connected && view.tools
        }

        GridLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: obs.connected && !view.tools
            columns: !view.wide ? 1 : view.squat ? 3 : 4
            columnSpacing: 24
            rowSpacing: 24

            ObsPreview {
                Layout.columnSpan: view.squat ? 3 : 1
                Layout.preferredWidth: view.wide && !view.squat ? 820 : -1
                Layout.preferredHeight: !view.wide ? 620 : view.squat ? 440 : -1
                Layout.fillWidth: !view.wide || view.squat
                Layout.fillHeight: view.wide && !view.squat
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

    ObsToolsPage {
        // Below the bar, however many rows it takes, where the studio page otherwise is.
        x: 24
        y: bar.y + bar.height + 44
        width: view.width - 48
        height: view.height - y - 24
        visible: obs.connected && view.tools
        theme: view.theme
        wide: view.wide
        form: asking
        picker: choosing
    }

    FormSheet {
        id: asking

        theme: view.theme
    }

    PickList {
        id: choosing

        property var then: null

        function ask(rows, chosen) {
            model = rows;
            then = chosen;
            visible = true;
        }

        theme: view.theme
        anchors.fill: parent
        onPicked: name => then(name)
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
