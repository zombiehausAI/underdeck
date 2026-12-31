import QtQuick

// What to do about one line of chat. A ban takes two taps.
Sheet {
    id: person

    property string messageId: ""
    property string userId: ""
    property string words: ""
    property bool sure: false

    function open(message, user, name, said) {
        messageId = message;
        userId = user;
        words = said;
        title = name;
        sure = false;
        show();
    }

    Column {
        width: parent.width
        spacing: 20

        Text {
            width: parent.width
            text: person.words
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            maximumLineCount: 4
            elide: Text.ElideRight
            color: "#c9cbd6"
            font.pixelSize: 24 * look.textScale
        }

        Flow {
            width: parent.width
            spacing: 12

            Choice {
                theme: person.theme
                label: "Delete message"
                onTapped: {
                    twitch.remove(person.messageId);
                    person.close();
                }
            }

            Repeater {
                model: [[60, "Time out 1 min"], [600, "Time out 10 min"]]

                Choice {
                    required property var modelData

                    theme: person.theme
                    label: modelData[1]
                    onTapped: {
                        twitch.timeout(person.userId, modelData[0]);
                        person.close();
                    }
                }
            }

            Choice {
                theme: person.theme
                label: person.sure ? "Tap again to ban" : "Ban"
                on: person.sure
                onTapped: {
                    if (!person.sure) {
                        person.sure = true;
                        return;
                    }
                    twitch.timeout(person.userId, 0);
                    person.close();
                }
            }

            Choice {
                theme: person.theme
                label: "Shoutout"
                onTapped: {
                    twitch.shoutout(person.userId);
                    person.close();
                }
            }

            Choice {
                theme: person.theme
                label: "Close"
                onTapped: person.close()
            }
        }
    }
}
