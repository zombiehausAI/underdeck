import QtQuick
import QtQuick.Layouts

// Record, clips, streaming and the virtual camera, with how OBS is coping.
GridLayout {
    id: bar

    required property Theme theme
    required property bool wide
    property bool sure: false // ending or starting a stream takes a second tap
    signal pickReplay()
    signal close()
    property bool tools: false // the second page, with the finer controls
    signal toggleTools()

    columns: wide ? 3 : 1
    columnSpacing: 12
    rowSpacing: 12

    Timer {
        id: doubt

        interval: 3000
        onTriggered: bar.sure = false
    }

    Flow {
        Layout.fillWidth: true
        spacing: 12

        Choice {
            theme: bar.theme
            enabled: obs.connected
            label: obs.recording ? "Stop recording" : "Record"
            on: obs.recording
            onTapped: obs.toggleRecord()
        }

        Choice {
            theme: bar.theme
            visible: obs.recording
            label: obs.paused ? "Resume" : "Pause"
            on: obs.paused
            onTapped: obs.togglePause()
        }

        Choice {
            theme: bar.theme
            enabled: obs.connected
            label: bar.sure ? (obs.streaming ? "Tap to end" : "Tap to go live") : obs.streaming ? "Live · end" : "Stream"
            on: obs.streaming || bar.sure
            onTapped: {
                if (bar.sure)
                    obs.toggleStream();
                bar.sure = !bar.sure;
                doubt.restart();
            }
        }

        Choice {
            theme: bar.theme
            enabled: obs.connected
            label: obs.saved ? "Saved" : obs.replaying ? "Save clip" : "Replay off"
            on: obs.saved
            onTapped: obs.replaying ? obs.saveClip() : bar.pickReplay()
        }

        Choice {
            theme: bar.theme
            visible: obs.replaying
            label: "Replay length"
            onTapped: bar.pickReplay()
        }

        Choice {
            theme: bar.theme
            enabled: obs.connected
            label: "Tools"
            on: bar.tools
            onTapped: bar.toggleTools()
        }

        Choice {
            theme: bar.theme
            enabled: obs.connected
            label: "Virtual camera"
            on: obs.virtualCam
            onTapped: obs.toggleVirtualCam()
        }
    }

    Label {
        readonly property var stats: obsStudio.stats

        Layout.fillWidth: !bar.wide
        wrapMode: Text.Wrap
        theme: bar.theme
        text: obsTools.note ? obsTools.note : stats.fps === undefined ? "" : [
            stats.recorded ? "REC " + stats.recorded : "",
            stats.streamed ? "LIVE " + stats.streamed : "",
            Math.round(stats.fps) + " fps",
            "CPU " + stats.cpu.toFixed(1) + "%",
            "Dropped " + stats.dropped.toFixed(1) + "%",
            Math.round(stats.disk) + " GB free"].filter(part => part).join("   ")
        color: "#c9cbd6"
        opacity: 1
        font.pixelSize: 26 * look.textScale
    }

    Choice {
        theme: bar.theme
        label: "Close"
        onTapped: bar.close()
    }
}
