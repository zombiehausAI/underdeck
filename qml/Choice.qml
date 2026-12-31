import QtQuick

// A button in the settings panel. It keeps its own colours, so no look can hide it.
Btn {
    property bool on: false

    fixed: true
    ink: on ? "#14130f" : "#f4f4f6"
    color: on ? "#f4f4f6" : "#2a2d37"
    label: " "
}
