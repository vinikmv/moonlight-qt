import QtQuick 2.9
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import StreamingPreferences 1.0

NavigableDialog {
    id: profile
    parent: Overlay.overlay
    title: qsTr("Game video settings")
    standardButtons: Dialog.Save | Dialog.Cancel
    closePolicy: Popup.CloseOnEscape
    focus: true
    property string hostUuid
    property int appId
    property string appName
    readonly property bool valid: ((!videoWidth.text && !videoHeight.text) ||
                                   (videoWidth.acceptableInput && videoHeight.acceptableInput)) &&
                                  (!rate.text || rate.acceptableInput) &&
                                  (!bitrate.text || bitrate.acceptableInput)

    function loadValues(saved) {
        videoWidth.text = saved.resolution ? saved.resolution.width : ""
        videoHeight.text = saved.resolution ? saved.resolution.height : ""
        rate.text = saved.fps || ""
        bitrate.text = saved.bitrateKbps || ""
        hdr.currentIndex = saved.hdr === undefined ? 0 : (saved.hdr ? 1 : 2)
    }

    function openFor(host, app, name) {
        hostUuid = host
        appId = app
        appName = name
        loadValues(StreamingPreferences.appVideoOverrides(host, app))
        open()
    }

    onOpened: {
        standardButton(Dialog.Save).enabled = valid
        videoWidth.forceActiveFocus(Qt.TabFocusReason)
    }
    onValidChanged: if (visible) standardButton(Dialog.Save).enabled = valid
    onAccepted: {
        if (!valid) return
        var settings = {}
        if (videoWidth.text) settings.resolution = Qt.size(Number.fromLocaleString(Qt.locale("C"), videoWidth.text), Number.fromLocaleString(Qt.locale("C"), videoHeight.text))
        if (rate.text) settings.fps = Number.fromLocaleString(Qt.locale("C"), rate.text)
        if (bitrate.text) settings.bitrateKbps = Number.fromLocaleString(Qt.locale("C"), bitrate.text)
        if (hdr.currentIndex > 0) settings.hdr = hdr.currentIndex === 1
        StreamingPreferences.saveAppVideoOverrides(hostUuid, appId, settings)
    }

    contentItem: ColumnLayout {
        spacing: 8
        Label {
            text: profile.appName
            textFormat: Text.PlainText
            font.bold: true
            elide: Text.ElideRight
            Layout.maximumWidth: 360
        }
        Label {
            text: qsTr("Leave fields blank to use global settings.")
            wrapMode: Text.Wrap
            Layout.maximumWidth: 360
        }
        GridLayout {
            columns: 2
            columnSpacing: 18
            Label { text: qsTr("Resolution") }
            RowLayout {
                TextField {
                    id: videoWidth
                    Accessible.name: qsTr("Width")
                    placeholderText: text ? "" : String(StreamingPreferences.width)
                    validator: IntValidator { locale: "C"; bottom: 256; top: 8192 }
                    inputMethodHints: Qt.ImhDigitsOnly
                    Layout.preferredWidth: 88
                }
                Label { text: "×" }
                TextField {
                    id: videoHeight
                    Accessible.name: qsTr("Height")
                    placeholderText: text ? "" : String(StreamingPreferences.height)
                    validator: IntValidator { locale: "C"; bottom: 256; top: 8192 }
                    inputMethodHints: Qt.ImhDigitsOnly
                    Layout.preferredWidth: 88
                }
            }
            Label { text: qsTr("Frame rate (FPS)") }
            TextField {
                id: rate
                Accessible.name: qsTr("Frame rate (FPS)")
                placeholderText: text ? "" : String(StreamingPreferences.fps)
                validator: IntValidator { locale: "C"; bottom: 10; top: 9999 }
                inputMethodHints: Qt.ImhDigitsOnly
                Layout.fillWidth: true
            }
            Label { text: qsTr("Bitrate (kbps)") }
            TextField {
                id: bitrate
                Accessible.name: qsTr("Bitrate (kbps)")
                placeholderText: text ? "" : String(StreamingPreferences.bitrateKbps)
                validator: IntValidator { locale: "C"; bottom: 500; top: StreamingPreferences.unlockBitrate ? 500000 : 150000 }
                inputMethodHints: Qt.ImhDigitsOnly
                Layout.fillWidth: true
            }
            Label { text: "HDR" }
            ComboBox {
                id: hdr
                Accessible.name: "HDR"
                model: [StreamingPreferences.enableHdr ? qsTr("Global (on)") : qsTr("Global (off)"),
                        qsTr("On"), qsTr("Off")]
                Layout.fillWidth: true
            }
        }
        Button {
            text: qsTr("Use global settings")
            flat: true
            onClicked: profile.loadValues({})
        }
    }
}
