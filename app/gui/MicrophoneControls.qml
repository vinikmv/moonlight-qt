import QtQuick 2.9
import QtQuick.Controls 2.2
import StreamingPreferences 1.0
import SdlGamepadKeyNavigation 1.0

Column {
    id: controls
    spacing: 6
    property bool failed: false

    function stopTest() {
        endTest.stop()
        poll.stop()
        preview.stop()
        meter.value = 0
        failed = false
    }

    property bool learning: false
    property string warning: ""
    readonly property string shortcut: StreamingPreferences.shortcutLabel(StreamingPreferences.micShortcut)

    function cancelCapture() {
        if (learning) SdlGamepadKeyNavigation.captureShortcut(false)
    }

    function setShortcut(name) {
        StreamingPreferences.micShortcut = name
        StreamingPreferences.micShortcutCorrected = false
    }

    onVisibleChanged: if (!visible) {
        cancelCapture()
        stopTest()
    }
    Connections {
        target: SdlGamepadKeyNavigation
        function onShortcutCaptured(name) {
            if (!controls.learning) return
            controls.learning = false
            controls.warning = ""
            if (name) controls.setShortcut(name)
        }
        function onShortcutRejected(reserved) {
            controls.warning = reserved ? qsTr("Moonlight uses this shortcut. Choose another.")
                                        : qsTr("Unsupported input. Try a letter, F1–F12, Ctrl or Alt.")
        }
    }
    MicrophonePreview { id: preview }
    Timer {
        id: poll
        interval: 80
        repeat: true
        onTriggered: meter.value = preview.level()
    }
    Timer {
        id: endTest
        interval: 10000
        onTriggered: controls.stopTest()
    }
    CheckBox {
        width: parent.width
        visible: Qt.platform.os === "windows"
        text: qsTr("Show microphone indicator while streaming")
        checked: StreamingPreferences.showMicOverlay
        onToggled: StreamingPreferences.showMicOverlay = checked
        ToolTip.visible: hovered
        ToolTip.delay: 750
        ToolTip.text: qsTr("When off, the indicator still appears with statistics (Ctrl+Alt+Shift+S) and briefly after muting or unmuting.")
    }
    CheckBox {
        id: ptt
        width: parent.width
        text: qsTr("Push to talk")
        checked: StreamingPreferences.micPushToTalk
        onToggled: StreamingPreferences.micPushToTalk = checked
    }
    Column {
        width: parent.width
        spacing: 4
        visible: ptt.checked
        Label {
            width: parent.width
            wrapMode: Text.Wrap
            text: qsTr("Hold %1 to talk.").arg(controls.shortcut)
            font.bold: true
        }
        Flow {
            width: parent.width
            spacing: 8
            Button {
                id: change
                text: controls.learning ? qsTr("Cancel (Esc)") : qsTr("Change")
                Accessible.name: controls.learning ? text : qsTr("Change shortcut: %1").arg(controls.shortcut)
                highlighted: controls.learning
                Rectangle {
                    anchors.fill: parent
                    visible: change.activeFocus
                    color: "transparent"
                    border.color: "skyblue"
                    border.width: 2
                    radius: height / 2
                }
                onActiveFocusChanged: if (!activeFocus) controls.cancelCapture()
                onClicked: {
                    if (controls.learning) {
                        controls.cancelCapture()
                        return
                    }
                    controls.stopTest()
                    forceActiveFocus(Qt.TabFocusReason)
                    controls.learning = true
                    SdlGamepadKeyNavigation.captureShortcut(true)
                }
            }
            Button {
                text: qsTr("Restore F8")
                enabled: !controls.learning && (StreamingPreferences.micShortcut !== "F8" || StreamingPreferences.micShortcutCorrected)
                onClicked: controls.setShortcut("F8")
            }
        }
        Label {
            width: parent.width
            wrapMode: Text.Wrap
            visible: controls.learning || StreamingPreferences.micShortcutCorrected
            text: controls.warning || (controls.learning ?
                  qsTr("Press a key or combination, Mouse 4/5 or a gamepad button. Release Ctrl or Alt to use it alone.") :
                  qsTr("Invalid shortcut. F8 was restored."))
        }
        CheckBox {
            width: parent.width
            text: qsTr("Also send this input to the game")
            checked: StreamingPreferences.micPassThrough
            onToggled: StreamingPreferences.micPassThrough = checked
        }
        Label {
            width: parent.width
            wrapMode: Text.Wrap
            text: qsTr("Local shortcuts take priority. Check game bindings separately.")
                  + (StreamingPreferences.micShortcut.indexOf("Pad:") === 0 ?
                     " " + qsTr("This button may also control the local menu, exit or mouse emulation.") : "")
        }
    }
    Label {
        width: parent.width
        wrapMode: Text.Wrap
        text: qsTr("Ctrl+Alt+Shift+B mutes or unmutes during streaming. Changes apply on the next connection.")
    }
    Button {
        enabled: !controls.learning
        text: poll.running ? qsTr("Stop test") : qsTr("Test microphone (10 s)")
        onClicked: {
            if (poll.running) {
                controls.stopTest()
                return
            }
            controls.failed = !preview.start(StreamingPreferences.micCaptureDevice)
            if (!controls.failed) {
                endTest.start()
                poll.start()
            }
        }
    }
    ProgressBar {
        id: meter
        width: parent.width
        visible: poll.running
        to: 100
        Accessible.name: qsTr("Microphone level")
    }
    Label {
        width: parent.width
        wrapMode: Text.Wrap
        visible: controls.failed || poll.running
        text: controls.failed ? qsTr("Cannot open the microphone. Check the input device and permissions.")
                              : qsTr("Local level only. No recording or transmission.")
    }
}
