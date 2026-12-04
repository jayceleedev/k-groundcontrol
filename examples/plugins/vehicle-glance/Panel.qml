import QtQuick
import QtQuick.Layouts
import Kgc.Ui
import Kgc.Addon

// Shown in the centre area while its entry is open; destroyed when another panel opens.
Item {
    id: root
    readonly property var vehicle: Addon.activeVehicle

    function number(value, decimals) {
        return Number.isFinite(value) ? value.toFixed(decimals) : "–"
    }

    MessageSubscription {
        id: hud
        name: "VFR_HUD"   // sysid 0 = active vehicle, compid 1 = its autopilot, latest value up to 20 Hz
        property var fields: ({})
        property int count: 0
        onReceived: message => { fields = message.fields; count += 1 }
    }

    EmptyState {
        objectName: "glanceEmpty"
        anchors.centerIn: parent
        width: Math.min(parent.width - Theme.inset * 4, Theme.controlHeight * 10)
        visible: !root.vehicle
        title: "No active vehicle"
        detail: "Connect a vehicle to see its mode, altitude and battery"
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.inset * 2
        spacing: Theme.inset * 2
        visible: root.vehicle !== null

        Flow {
            Layout.fillWidth: true
            spacing: Theme.inset
            ValueTile { objectName: "glanceMode"; label: "Mode"; value: root.vehicle ? (root.vehicle.arming.modeName || "–") : "–" }
            ValueTile { objectName: "glanceAltitude"; label: "Relative altitude"; unit: "m"; value: root.vehicle ? root.number(root.vehicle.position.altRelM, 1) : "–" }
            ValueTile { objectName: "glanceVoltage"; label: "Battery"; unit: "V"; value: root.vehicle ? root.number(root.vehicle.battery.voltageV, 2) : "–" }
            ValueTile {
                objectName: "glanceRemaining"
                label: "Remaining"
                unit: "%"
                value: root.vehicle && root.vehicle.battery.remainingPct >= 0 ? String(root.vehicle.battery.remainingPct) : "–"
            }
        }

        Card {
            Layout.fillWidth: true
            title: "VFR_HUD"
            KeyValueRow { objectName: "glanceAirspeed"; width: parent.width; label: "Airspeed (m/s)"; value: root.number(hud.fields.airspeed, 1) }
            KeyValueRow { objectName: "glanceGroundspeed"; width: parent.width; label: "Groundspeed (m/s)"; value: root.number(hud.fields.groundspeed, 1) }
            KeyValueRow { objectName: "glanceThrottle"; width: parent.width; label: "Throttle (%)"; value: hud.fields.throttle === undefined ? "–" : String(hud.fields.throttle) }
            KeyValueRow { objectName: "glancePanelCount"; width: parent.width; label: "Shown since the panel opened"; value: String(hud.count) }
        }

        Card {
            Layout.fillWidth: true
            title: "Counted by the background part"
            KeyValueRow { objectName: "glanceVfrCount"; width: parent.width; label: "VFR_HUD"; value: String(Shared.vfrHudCount) }
            KeyValueRow { objectName: "glanceSysCount"; width: parent.width; label: "SYS_STATUS"; value: String(Shared.sysStatusCount) }
            KeyValueRow {
                objectName: "glanceSavedTotal"
                width: parent.width
                label: "Saved total"
                value: Shared.savedTotal + (Shared.savedAt ? " at " + Shared.savedAt + " UTC" : "")
            }
        }

        Item { Layout.fillHeight: true }

        Text {
            objectName: "glanceIdentity"
            Layout.fillWidth: true
            text: Addon.id + " " + Addon.version + " · API " + Addon.apiVersion + " · app API " + Addon.appApiVersion + " · " + Addon.language
            color: Theme.inkMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
            elide: Text.ElideRight
        }
    }
}
