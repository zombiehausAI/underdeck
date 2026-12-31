import QtQuick

// The visualiser over the whole screen. The track and buttons show when it opens or is
// tapped, then get out of the way.
Rectangle {
    id: view

    required property Theme theme
    property bool controls: true
    readonly property var styles: picture.styles

    function open() {
        visible = true;
        show();
    }

    function show() {
        controls = true;
        away.restart();
    }

    visible: false
    color: theme.background
    onVisibleChanged: spectrum.watch(visible)

    Timer {
        id: away

        interval: 6000
        onTriggered: view.controls = false
    }

    Visualiser {
        id: picture

        anchors.fill: parent
        anchors.margins: Math.round(view.height * 0.07)
        theme: view.theme
        active: view.visible
    }

    MouseArea {
        anchors.fill: parent
        onClicked: view.controls ? view.controls = false : view.show()
    }

    Item {
        anchors.fill: parent
        opacity: view.controls ? 1 : 0
        visible: opacity > 0

        Behavior on opacity { NumberAnimation { duration: 250 } }

        Rectangle {
            width: parent.width
            height: styles.height + 40
            color: view.theme.fade(view.theme.background, 0.85)

            Flow {
                id: styles

                x: 20
                y: 20
                width: parent.width - 40
                spacing: 12

                Repeater {
                    model: picture.styles

                    Choice {
                        required property var modelData

                        theme: view.theme
                        label: modelData[1]
                        on: picture.style === modelData[0]
                        onTapped: {
                            look.set("visualiser", modelData[0]);
                            view.show();
                        }
                    }
                }

                Choice {
                    theme: view.theme
                    label: "Close"
                    onTapped: view.visible = false
                }
            }
        }

        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: track.height + buttons.height + 48
            color: view.theme.fade(view.theme.background, 0.85)

            // Keeps a tap beside the buttons from hiding them.
            MouseArea {
                anchors.fill: parent
                onClicked: view.show()
            }

            Label {
                id: track

                theme: view.theme
                x: 24
                y: 12
                width: parent.width - 48
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: media.current && media.current.title
                    ? [media.current.title, media.current.artist].filter(part => part).join(" · ") : "Nothing playing"
                font.pixelSize: 32 * look.textScale
                font.weight: Font.Bold
            }

            Transport {
                id: buttons

                theme: view.theme
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: track.bottom
                anchors.topMargin: 16
                width: Math.min(implicitWidth, parent.width)
            }
        }
    }
}
