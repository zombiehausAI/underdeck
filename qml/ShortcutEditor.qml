import QtQuick
import "icons.js" as Icons

// Making or changing one button: its name, look and what it does, step by step.
Sheet {
    id: sheet

    property int pad: 0
    property int index: -1
    property string icon: ""
    property string colour: ""
    property var steps: []
    property string adding: "" // the kind of step being filled in
    property string complaint: ""
    readonly property var kinds: ({ app: "Open a program", url: "Open a web page", command: "Run a command",
                                    wait: "Wait" })

    function edit(which, at) {
        const button = at < 0 ? {} : pads.all[which][at];
        pad = which;
        index = at;
        nameField.text = button.name ?? "";
        icon = button.icon ?? "";
        colour = button.colour ?? "";
        steps = (button.steps ?? []).slice();
        adding = "";
        complaint = "";
        apps.refresh();
        show();
    }

    function addStep(type, value) {
        if (value.trim() === "" || (type === "wait" && !(Number(value) >= 1 && Number(value) <= 60))) {
            complaint = type === "wait" ? "Type a number of seconds, 1 to 60." : "Type something first.";
            return;
        }
        steps = steps.concat({ type: type, value: value.trim() });
        adding = "";
        complaint = "";
    }

    function describe(step) {
        if (step.type === "wait")
            return "Wait " + step.value + " s";
        const app = step.type === "app" ? apps.all.find(one => one.id === step.value) : null;
        return kinds[step.type] + ": " + (app ? app.name : step.value);
    }

    function save() {
        const button = { name: nameField.text, icon: icon, colour: colour, steps: steps };
        if (pads.save(pad, index, button))
            close();
        else
            complaint = "Give it at least one step it can use.";
    }

    title: index < 0 ? "New shortcut" : "Change shortcut"

    Column {
        width: parent.width
        spacing: 16

        Text {
            width: parent.width
            visible: text !== ""
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            text: sheet.complaint
            color: "#ffb020"
            font.pixelSize: 24 * look.textScale
        }

        Field {
            id: nameField

            width: parent.width
            theme: sheet.theme
            label: "Name (tap, then type)"
        }

        Repeater {
            model: sheet.steps

            Row {
                id: line

                required property var modelData
                required property int index

                width: parent.width
                spacing: 12

                Text {
                    width: parent.width - drop.width - 12
                    height: drop.height
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: (line.index + 1) + ".  " + sheet.describe(line.modelData)
                    color: "#f4f4f6"
                    font.pixelSize: 26 * look.textScale
                }

                Choice {
                    id: drop

                    theme: sheet.theme
                    label: "Take out"
                    onTapped: sheet.steps = sheet.steps.filter((step, at) => at !== line.index)
                }
            }
        }

        Flow {
            width: parent.width
            spacing: 8
            visible: sheet.steps.length < 10

            Repeater {
                model: ["app", "url", "command", "wait"]

                Choice {
                    required property string modelData

                    theme: sheet.theme
                    label: "+ " + sheet.kinds[modelData]
                    on: sheet.adding === modelData
                    onTapped: {
                        sheet.adding = sheet.adding === modelData ? "" : modelData;
                        sheet.complaint = "";
                        entry.text = "";
                        if (sheet.adding && sheet.adding !== "app")
                            entry.focusInput();
                    }
                }
            }
        }

        Row {
            width: parent.width
            spacing: 12
            visible: sheet.adding !== "" && sheet.adding !== "app"

            Field {
                id: entry

                width: parent.width - put.width - 12
                theme: sheet.theme
                label: sheet.adding === "url" ? "Address, such as youtube.com"
                    : sheet.adding === "wait" ? "Seconds" : "Command, as in a terminal"
                onAccepted: sheet.addStep(sheet.adding, text)
            }

            Choice {
                id: put

                theme: sheet.theme
                label: "Add step"
                onTapped: sheet.addStep(sheet.adding, entry.text)
            }
        }

        ListView {
            width: parent.width
            height: 240
            visible: sheet.adding === "app"
            clip: true
            spacing: 8
            boundsBehavior: Flickable.StopAtBounds
            model: visible ? apps.all : []

            delegate: Choice {
                required property var modelData

                width: ListView.view.width
                theme: sheet.theme
                label: modelData.name
                onTapped: sheet.addStep("app", modelData.id)
            }
        }

        Flow {
            width: parent.width
            spacing: 8

            Repeater {
                model: [""].concat(Object.keys(Icons.paths))

                Rectangle {
                    id: pick

                    required property string modelData

                    width: 72
                    height: 72
                    radius: 14
                    color: sheet.icon === modelData ? "#f4f4f6" : "#2a2d37"

                    Icon {
                        anchors.centerIn: parent
                        visible: pick.modelData !== ""
                        path: Icons.paths[pick.modelData] ?? ""
                        color: sheet.icon === pick.modelData ? "#14130f" : "#f4f4f6"
                        size: 36
                    }

                    Text {
                        anchors.centerIn: parent
                        visible: pick.modelData === ""
                        text: "Auto"
                        color: sheet.icon === "" ? "#14130f" : "#f4f4f6"
                        font.pixelSize: 22 * look.textScale
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: sheet.icon = pick.modelData
                    }
                }
            }
        }

        Row {
            spacing: 8

            Repeater {
                model: Icons.colours

                Rectangle {
                    id: swatch

                    required property string modelData

                    width: 72
                    height: 72
                    radius: 36
                    color: modelData || "#2a2d37"
                    border.width: sheet.colour === modelData ? 4 : 0
                    border.color: "#f4f4f6"

                    MouseArea {
                        anchors.fill: parent
                        onClicked: sheet.colour = swatch.modelData
                    }
                }
            }
        }

        Row {
            anchors.right: parent.right
            spacing: 12

            Choice {
                theme: sheet.theme
                visible: sheet.index >= 0
                label: "◀ Earlier"
                enabled: sheet.index > 0
                onTapped: {
                    pads.move(sheet.pad, sheet.index, -1);
                    sheet.index--;
                }
            }

            Choice {
                theme: sheet.theme
                visible: sheet.index >= 0
                label: "Later ▶"
                enabled: sheet.index < pads.all[sheet.pad].length - 1
                onTapped: {
                    pads.move(sheet.pad, sheet.index, 1);
                    sheet.index++;
                }
            }

            Choice {
                theme: sheet.theme
                visible: sheet.index >= 0
                label: "Delete"
                onTapped: {
                    pads.remove(sheet.pad, sheet.index);
                    sheet.close();
                }
            }

            Choice {
                theme: sheet.theme
                label: "Cancel"
                onTapped: sheet.close()
            }

            Choice {
                theme: sheet.theme
                label: "Save"
                on: true
                onTapped: sheet.save()
            }
        }
    }
}
