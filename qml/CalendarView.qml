import QtQuick

// The month beside everything coming up.
Rectangle {
    id: view

    required property Theme theme
    required property bool wide
    property date shown: new Date()
    property bool sure: false // removing takes a second tap

    function open() {
        shown = new Date();
        sure = false;
        visible = true;
    }

    visible: false
    color: "#0b0c12"

    MouseArea { anchors.fill: parent }

    Item {
        id: month

        readonly property var first: new Date(view.shown.getFullYear(), view.shown.getMonth(), 1)
        // Weeks start on Monday.
        readonly property int blank: (first.getDay() + 6) % 7
        // Every day an event covers.
        readonly property var busy: {
            const days = [];
            for (const event of calendar.events) {
                const day = new Date(event.start);
                do {
                    days.push(day.toDateString());
                    day.setDate(day.getDate() + 1);
                    day.setHours(0, 0, 0, 0);
                } while (day < event.end && days.length < 2000);
            }
            return days;
        }

        x: 24
        y: 24
        width: view.wide ? 900 : view.width - 48
        height: view.wide ? view.height - 48 : 620

        Label {
            theme: view.theme
            text: month.first.toLocaleDateString(Qt.locale(), "MMMM yyyy")
            color: "#f4f4f6"
            opacity: 1
            font.pixelSize: 40 * look.textScale
        }

        Grid {
            id: grid

            y: 72
            columns: 7

            Repeater {
                model: 7 + 42

                Item {
                    id: cell

                    required property int index
                    readonly property var date: new Date(month.first.getFullYear(), month.first.getMonth(),
                                                         index - 7 - month.blank + 1)
                    readonly property bool heading: index < 7
                    readonly property bool inside: !heading && date.getMonth() === month.first.getMonth()
                    readonly property bool today: inside && date.toDateString() === new Date().toDateString()

                    width: month.width / 7
                    height: heading ? 40 : (month.height - 112) / 6

                    Rectangle {
                        anchors.centerIn: parent
                        width: Math.min(parent.width, parent.height) - 8
                        height: width
                        radius: width / 2
                        color: "#4a6fd6"
                        visible: cell.today
                    }

                    Text {
                        anchors.centerIn: parent
                        text: cell.heading ? ["Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"][cell.index]
                            : cell.date.getDate()
                        color: cell.heading ? "#a9abb6" : cell.inside ? "#f4f4f6" : "#4a4d58"
                        font.family: view.theme.font
                        font.pixelSize: (cell.heading ? 20 : 30) * look.textScale
                    }

                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.bottom: parent.bottom
                        width: 8
                        height: 8
                        radius: 4
                        color: "#ffb020"
                        visible: cell.inside && month.busy.indexOf(cell.date.toDateString()) >= 0
                    }
                }
            }
        }
    }

    Row {
        id: buttons

        anchors.right: parent.right
        anchors.rightMargin: 24
        y: view.wide ? 24 : 668
        spacing: 12

        Choice {
            theme: view.theme
            label: "Add calendar"
            onTapped: {
                adding.show();
            }
        }

        Choice {
            theme: view.theme
            visible: calendar.count > 0
            label: view.sure ? "Tap to remove all" : "Remove"
            on: view.sure
            onTapped: {
                if (view.sure)
                    calendar.removeAll();
                view.sure = !view.sure;
            }
        }

        Choice {
            theme: view.theme
            label: "Close"
            onTapped: view.visible = false
        }
    }

    ListView {
        x: view.wide ? month.width + 60 : 24
        y: view.wide ? 112 : 756
        width: view.width - x - 24
        height: view.height - y - 24
        spacing: 10
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        model: calendar.events.filter(event => !event.over)

        delegate: Rectangle {
            id: card

            required property var modelData

            width: ListView.view.width
            height: 76
            radius: 18
            color: "#1b1d26"

            Text {
                id: time

                x: 24
                anchors.verticalCenter: parent.verticalCenter
                width: 300
                text: card.modelData.start.toLocaleDateString(Qt.locale(), "ddd d MMM") + (card.modelData.allDay ? ""
                    : "  " + Qt.formatTime(card.modelData.start, look.values["clock.12h"] ? "h:mm ap" : "HH:mm"))
                color: "#a9abb6"
                font.family: view.theme.font
                font.pixelSize: 24 * look.textScale
                elide: Text.ElideRight
            }

            Text {
                anchors.left: time.right
                anchors.right: parent.right
                anchors.margins: 16
                anchors.verticalCenter: parent.verticalCenter
                text: card.modelData.title
                textFormat: Text.PlainText
                color: "#f4f4f6"
                font.family: view.theme.font
                font.pixelSize: 28 * look.textScale
                elide: Text.ElideRight
            }
        }
    }

    Label {
        theme: view.theme
        x: view.wide ? month.width + 60 : 24
        y: view.wide ? 130 : 776
        width: view.width - x - 24
        visible: calendar.count === 0 || calendar.status !== ""
        wrapMode: Text.Wrap
        text: calendar.status || "Tap Add calendar and paste your calendar's private address. Google and Outlook "
            + "both show one in the calendar's settings, ending in .ics."
        color: "#f4f4f6"
        opacity: 1
        font.pixelSize: 28 * look.textScale
    }

    AskSheet {
        id: adding
        title: "Calendar"

        theme: view.theme
        question: "Paste your calendar's private address (it usually ends in .ics):"
        complaint: "That is not an address. It should start with https:// or webcal://."
        accept: text => calendar.add(text)
    }
}
