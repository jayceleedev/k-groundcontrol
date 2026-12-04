import QtQml
import Kgc.Addon

// Runs from app start until exit or Reload, whether the panel is open or not.
QtObject {
    id: root
    // The total survives restarts because it is kept in the plugin's own settings.
    readonly property int startTotal: Addon.setting("total", 0)

    property MessageSubscription vfrHud: MessageSubscription {
        name: "VFR_HUD"
        sysid: -1    // every known vehicle
        every: true  // every message, not only the latest one
        onReceived: message => Shared.vfrHudCount += 1
    }
    property MessageSubscription sysStatus: MessageSubscription {
        name: "SYS_STATUS"
        sysid: -1
        every: true
        onReceived: message => Shared.sysStatusCount += 1
    }
    property Timer saver: Timer {
        interval: 10000
        repeat: true
        running: true
        onTriggered: root.save()
    }

    function save() {
        const total = startTotal + Shared.vfrHudCount + Shared.sysStatusCount
        if (Addon.setSetting("total", total)) {
            Shared.savedTotal = total
            Shared.savedAt = new Date().toISOString().substring(11, 19)
        }
    }

    Component.onCompleted: Shared.savedTotal = startTotal
    Component.onDestruction: save()
}
