import QtQuick
import QtQuick.Layouts
import Kgc.Ui
import Kgc.Addon

// Every button calls one Kgc.Addon 1.1 member and prints what came back.
Item {
    id: root
    readonly property var vehicle: Addon.activeVehicle
    readonly property string altitudeParam: "RTL_ALT_M"   // ArduCopter 4.7: return altitude in metres
    property var lines: []
    property var altitude: ({known: false})

    function show(what, result) {
        let text = what + " → " + (result.status !== undefined ? result.status : (result.ok ? "ok" : "not ok"))
        if (result.result !== undefined && result.result >= 0) text += " (" + result.result + ")"
        if (result.reason) text += ", " + result.reason
        lines = [text].concat(lines).slice(0, 8)
        console.log(text)
    }
    function readAltitude() {
        altitude = root.vehicle ? root.vehicle.param(altitudeParam) : {known: false}
    }

    onVehicleChanged: readAltitude()
    Connections {
        target: root.vehicle
        function onParamChanged(name) { if (name === root.altitudeParam) root.readAltitude() }
        function onParamsReadyChanged() { root.readAltitude() }
    }

    MessageSubscription {
        id: battery
        name: "BATTERY_STATUS"
        property int count: 0
        property real millivolts: NaN
        onReceived: message => { count += 1; millivolts = message.fields.voltages[0] }
    }

    EmptyState {
        objectName: "toolsEmpty"
        anchors.centerIn: parent
        width: Math.min(parent.width - Theme.inset * 4, Theme.controlHeight * 10)
        visible: !root.vehicle
        title: "No active vehicle"
        detail: "Start ArduCopter SITL and connect it"
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.inset * 2
        spacing: Theme.inset * 2
        visible: root.vehicle !== null

        Flow {
            Layout.fillWidth: true
            spacing: Theme.inset
            ActionButton {
                objectName: "toolsLoiter"
                text: "Mode LOITER"
                onClicked: root.vehicle.setMode("LOITER", result => root.show("setMode LOITER", result))
            }
            ActionButton {
                objectName: "toolsGuided"
                text: "Mode GUIDED"
                onClicked: root.vehicle.setMode("GUIDED", result => root.show("setMode GUIDED", result))
            }
            ActionButton {
                objectName: "toolsRequest"
                kind: "secondary"
                text: "Request BATTERY_STATUS"
                onClicked: root.vehicle.sendCommand({command: 512, param1: 147}, result => root.show("command 512", result))
            }
            ActionButton {
                objectName: "toolsArm"
                kind: "secondary"
                text: "Arm (refused)"
                onClicked: root.vehicle.sendCommand({command: 400, param1: 1}, result => root.show("command 400", result))
            }
            ActionButton {
                objectName: "toolsFlyHold"
                kind: "secondary"
                text: "Solo fly hold (refused)"
                onClicked: root.vehicle.sendCommand({command: 42002}, result => root.show("command 42002", result))
            }
            ActionButton {
                objectName: "toolsAltitude"
                kind: "secondary"
                text: root.altitudeParam + " + 1 m"
                enabled: root.altitude.known
                onClicked: root.vehicle.writeParam(root.altitudeParam, root.altitude.value + 1,
                                                   result => root.show("writeParam " + root.altitudeParam, result))
            }
            ActionButton {
                objectName: "toolsTune"
                kind: "secondary"
                text: "Play tune"
                onClicked: root.show("sendRaw PLAY_TUNE", root.vehicle.sendRaw("PLAY_TUNE", {tune: "MFT200L8CDE"}))
            }
            TextBox {   // the text Notify sends; type into it to try the keyboard in your panel
                id: note
                objectName: "toolsNoteText"
                placeholderText: "Notification text"
                text: "Hello from SITL tools"
            }
            ActionButton {
                objectName: "toolsNotify"
                kind: "secondary"
                text: "Notify"
                onClicked: root.show("notify", {ok: Addon.notify(note.text, "info")})
            }
        }

        Card {
            Layout.fillWidth: true
            title: "Vehicle"
            KeyValueRow { objectName: "toolsModes"; width: parent.width; label: "Modes"; value: root.vehicle ? root.vehicle.modes.length + " (" + root.vehicle.arming.modeName + " now)" : "–" }
            KeyValueRow {
                objectName: "toolsAltitudeValue"
                width: parent.width
                label: root.altitudeParam
                value: root.altitude.known ? root.altitude.value.toFixed(2) + " (" + root.altitude.type + ")" : "unknown"
            }
            KeyValueRow {
                objectName: "toolsBattery"
                width: parent.width
                label: "BATTERY_STATUS received"
                value: battery.count + (Number.isFinite(battery.millivolts) ? ", " + battery.millivolts + " mV" : "")
            }
        }

        Card {
            Layout.fillWidth: true
            Layout.fillHeight: true
            title: "Results, newest first"
            Repeater {
                model: root.lines
                Text {
                    objectName: "toolsLine_" + index
                    required property string modelData
                    required property int index
                    text: modelData
                    color: Theme.ink
                    font.family: Theme.monoFamily
                    font.pixelSize: Theme.fontSize
                }
            }
        }
    }
}
