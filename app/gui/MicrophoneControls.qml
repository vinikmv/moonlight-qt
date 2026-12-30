import QtQuick 2.9
import QtQuick.Controls 2.2
import StreamingPreferences 1.0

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

    onVisibleChanged: if (!visible) stopTest()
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
        text: qsTr("Push to talk (hold F8)")
        checked: StreamingPreferences.micPushToTalk
        onToggled: StreamingPreferences.micPushToTalk = checked
    }
    Label {
        width: parent.width
        wrapMode: Text.Wrap
        text: qsTr("Ctrl+Alt+Shift+B mutes or unmutes during streaming. Push to talk applies on the next connection.")
    }
    Button {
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
