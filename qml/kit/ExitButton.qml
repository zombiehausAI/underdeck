import QtQuick
import ".." as Host

// Back to the dashboard. A page that places one sets "ownExit: true" on its root.
Host.Btn {
    fixed: true
    label: "‹ Dashboard"
    onTapped: pluginScreen.close()
}
