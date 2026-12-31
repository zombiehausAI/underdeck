import QtQuick
import QtQuick.Layouts

// What is going out, what is lined up in studio mode, and the settings that change both.
ColumnLayout {
    id: preview

    required property Theme theme
    signal pickTransition()
    signal pickProfile()
    signal pickCollection()

    spacing: 12

    component Shot: Rectangle {
        id: shot

        property string picture: ""
        property string caption: ""
        property color edge: "#2a2d37"

        Layout.fillWidth: true
        Layout.fillHeight: true
        radius: 16
        color: "black"
        border.width: 4
        border.color: edge

        Image {
            anchors.fill: parent
            anchors.margins: 4
            source: shot.picture
            fillMode: Image.PreserveAspectFit
            cache: false
        }

        Label {
            x: 16
            y: 10
            theme: preview.theme
            text: shot.caption
            color: "white"
            opacity: 1
            style: Text.Outline
            styleColor: "black"
            font.pixelSize: 22 * look.textScale
        }
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        spacing: 12

        Shot {
            visible: obsStudio.studioMode
            picture: obsStudio.previewPicture
            caption: "Lined up: " + obsStudio.previewScene
            edge: "#3fae6a"
        }

        Shot {
            picture: obsStudio.picture
            caption: "On air: " + obs.scene
            edge: obs.streaming || obs.recording ? "#d9483f" : "#2a2d37"
        }
    }

    // Studio mode's fader bar: drag to blend by hand, all the way to finish.
    Slide {
        property real at: 0

        Layout.fillWidth: true
        implicitHeight: 56
        visible: obsStudio.studioMode
        theme: preview.theme
        onSheet: true
        value: 0
        onMoved: to => {
            at = to;
            obsTools.fade(to, false);
        }
        onReleased: obsTools.fade(at >= 0.98 ? 1 : at, true)
    }

    Flow {
        Layout.fillWidth: true
        spacing: 12

        Choice {
            theme: preview.theme
            label: "Studio mode"
            on: obsStudio.studioMode
            onTapped: obsStudio.setStudioMode(!obsStudio.studioMode)
        }

        Choice {
            theme: preview.theme
            visible: obsStudio.studioMode
            label: "Go"
            color: "#4a6fd6"
            onTapped: obsStudio.transitionNow()
        }

        Choice {
            theme: preview.theme
            label: obsStudio.transition || "Transition"
            onTapped: preview.pickTransition()
        }

        Choice {
            theme: preview.theme
            label: "Profile: " + obsStudio.profile
            onTapped: preview.pickProfile()
        }

        Choice {
            theme: preview.theme
            label: "Scenes: " + obsStudio.collection
            onTapped: preview.pickCollection()
        }
    }
}
