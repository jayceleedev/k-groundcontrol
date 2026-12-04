Plugin API 1.0

# The plugin API (`Kgc.Addon`)

The tables below are the promise of the plugin API.
The "Since" column gives the API version that added the member.

## Import

Write `import Kgc.Addon`, without a version number.

From `Panel.qml`:

```qml
import QtQuick
import QtQuick.Layouts
import Kgc.Ui
import Kgc.Addon
```

## `Addon`

`Addon` is a singleton. There is one in each plugin engine.
It knows only your plugin and cannot reach the `Addon` of another plugin.

| Member | Signature | Since | Meaning |
|---|---|---|---|
| `id` | `readonly property string id` | 1.0 | `plugin.json` `id` |
| `version` | `readonly property string version` | 1.0 | `plugin.json` `version` |
| `apiVersion` | `readonly property string apiVersion` | 1.0 | `plugin.json` `apiVersion` |
| `appApiVersion` | `readonly property string appApiVersion` | 1.0 | this app's plugin API: `"1.0"` in app 0.8.0, `"1.1"` in 0.8.1 and 0.8.2 |
| `folder` | `readonly property url folder` | 1.0 | your folder as a `file:` URL ending in `/` |
| `language` | `readonly property string language`, signal `languageChanged()` | 1.0 | `"ko"` or `"en"`, the app's language |
| `setting` | `var setting(string key, var fallback)` | 1.0 | your stored value, or `fallback` |
| `setSetting` | `bool setSetting(string key, var value)`, signal `settingChanged(string key)` | 1.0 | `false`: key not `^[A-Za-z0-9._-]{1,64}$`, value not JSON (bool, number, string, array, object), arrays and objects nested deeper than 32, more than 256 keys or more than 64 KiB in all |
| `removeSetting` | `void removeSetting(string key)` | 1.0 | `settingChanged(key)` follows when the key existed |
| `settingKeys` | `list<string> settingKeys()` | 1.0 | |
| `vehicles` | `readonly property list<AddonVehicle> vehicles`, signal `vehiclesChanged()` | 1.0 | connected vehicles |
| `activeVehicle` | `readonly property AddonVehicle activeVehicle`, signal `activeVehicleChanged()` | 1.0 | the vehicle the user chose, or `null` |
| `vehicle` | `AddonVehicle vehicle(int sysid)` | 1.0 | `null` when not connected |

From `Panel.qml`:

```qml
            text: Addon.id + " " + Addon.version + " · API " + Addon.apiVersion + " · app API " + Addon.appApiVersion + " · " + Addon.language
```

From `Background.qml`:

```qml
    // The total survives restarts because it is kept in the plugin's own settings.
    readonly property int startTotal: Addon.setting("total", 0)
```

From `Background.qml`:

```qml
    function save() {
        const total = startTotal + Shared.vfrHudCount + Shared.sysStatusCount
        if (Addon.setSetting("total", total)) {
            Shared.savedTotal = total
            Shared.savedAt = new Date().toISOString().substring(11, 19)
        }
    }
```

### Own settings

Own settings are kept in the app's record folder.
They are written at most 0.5 s after the first unsaved change; changes made in that time go into the same write.
They are also written on exit and on "Reload (다시 읽기)", and values written in `Component.onDestruction` are kept.
They are kept across update and rollback, and deleted when the plugin is removed (both from app 0.8.2).
They are not the app's settings, and nothing else can read them.

## `AddonVehicle`

The app makes these objects; you cannot create one.
An `AddonVehicle` in your properties becomes `null` when its vehicle disconnects.

| Member | Signature | Since | Meaning |
|---|---|---|---|
| `sysid` | `readonly property int sysid` | 1.0 | MAVLink system id |
| `active` | `readonly property bool active`, signal `activeChanged()` | 1.0 | it is `Addon.activeVehicle` |
| `firmware` | `readonly property string firmware`, `firmwareChanged()` | 1.0 | `"ArduPilot"`, `"PX4"` or `"MAVLink"` (any other autopilot) |
| `firmwareVersion` | `readonly property string firmwareVersion`, `firmwareVersionChanged()` | 1.0 | `"x.y.z"`, `""` until AUTOPILOT_VERSION arrives |
| `vehicleClass` | `readonly property string vehicleClass`, `vehicleClassChanged()` | 1.0 | `"multicopter"`, `"fixedWing"`, `"vtol"`, `"other"`, `"unknown"` |
| `link` `arming` `attitude` `position` `gps` `battery` `flight` `navTarget` | `readonly property var <name>`, signal `<name>Changed()` | 1.0 | plain objects, fields in the next table |
| `components` | `readonly property var components`, `componentsChanged()` | 1.0 | `[{compid, type}]`: components of this vehicle other than the autopilot, `type` = `MAV_TYPE`; dropped 5 s after their last HEARTBEAT |

Each property that changes has exactly one change signal, named after it (`sysid` never changes): `activeChanged`, `firmwareChanged`, `firmwareVersionChanged`, `vehicleClassChanged`, `componentsChanged`, and `<name>Changed` for the eight state objects.
There are no other names: there is no `capabilitiesChanged` and no `classChanged`.

From `Panel.qml`:

```qml
Item {
    id: root
    readonly property var vehicle: Addon.activeVehicle
```

From `Panel.qml`:

```qml
            ValueTile { objectName: "glanceMode"; label: "Mode"; value: root.vehicle ? (root.vehicle.arming.modeName || "–") : "–" }
            ValueTile { objectName: "glanceAltitude"; label: "Relative altitude"; unit: "m"; value: root.vehicle ? root.number(root.vehicle.position.altRelM, 1) : "–" }
            ValueTile { objectName: "glanceVoltage"; label: "Battery"; unit: "V"; value: root.vehicle ? root.number(root.vehicle.battery.voltageV, 2) : "–" }
```

## State fields

When a value is not known yet, a number is `NaN` (test it with `Number.isFinite`) or `-1`, a string is `""` and a boolean is `false`.
The names stay fixed while the API version is the same. Even when the app renames its own inner names, your plugin sees these.

| Object | Fields (type, value before data) | Source message |
|---|---|---|
| `link` | `connected` bool, `lost` bool, `lastMessageMs` number (app clock in ms, compare differences only; -1) | any |
| `arming` | `armed` bool, `modeId` number (custom mode, -1), `modeName` string (`""`), `systemStatus` number (`MAV_STATE`, -1) | HEARTBEAT |
| `attitude` | `rollDeg`, `pitchDeg`, `yawDeg` (NaN) | ATTITUDE |
| `position` | `latDeg`, `lonDeg`, `altAmslM`, `altRelM`, `groundSpeedMs`, `climbMs`, `headingDeg`, `homeLatDeg`, `homeLonDeg`, `homeAltAmslM` (NaN) | GLOBAL_POSITION_INT, HOME_POSITION |
| `gps` | `fixType` (-1), `satellites` (-1), `hdop` (NaN) | GPS_RAW_INT |
| `battery` | `voltageV` (NaN), `currentA` (NaN), `remainingPct` (-1) | SYS_STATUS |
| `flight` | `landedState` (`MAV_LANDED_STATE`, -1), `vtolState` (`MAV_VTOL_STATE`, -1); back to -1 after 5 s without the message or when the link is lost | EXTENDED_SYS_STATE |
| `navTarget` | `latDeg`, `lonDeg`, `altM`, `orbitRadiusM`, `orbitLatDeg`, `orbitLonDeg` (NaN), `targetCount` (0); cleared after 3 s without the message | POSITION_TARGET_GLOBAL_INT, ORBIT_EXECUTION_STATUS |

From `Panel.qml`:

```qml
    function number(value, decimals) {
        return Number.isFinite(value) ? value.toFixed(decimals) : "–"
    }
```

From `Panel.qml`:

```qml
            ValueTile {
                objectName: "glanceRemaining"
                label: "Remaining"
                unit: "%"
                value: root.vehicle && root.vehicle.battery.remainingPct >= 0 ? String(root.vehicle.battery.remainingPct) : "–"
            }
```

## `MessageSubscription` and the message object

Create `MessageSubscription` objects in your QML. A plugin may have at most 64.

| Member | Signature | Since | Meaning |
|---|---|---|---|
| `name` | `property string name` | 1.0 | message name of the ardupilotmega dialect (which includes common), upper case, e.g. `"VFR_HUD"`; an unknown name gives the problem `Unknown message: <name>` |
| `sysid` | `property int sysid: 0` | 1.0 | `0` the active vehicle (follows when the user switches), `-1` every connected vehicle, `n` that vehicle; messages of systems the app does not know are never delivered |
| `compid` | `property int compid: 1` | 1.0 | `1` the autopilot, `-1` every component, `n` that component (`0` matches nothing) |
| `every` | `property bool every: false` | 1.0 | `false`: the latest message per (sysid, compid), at most 20 per second; `true`: every message, sharing your plugin's budget of 50 per second; over the budget they are dropped and counted |
| `enabled` | `property bool enabled: true` | 1.0 | |
| `received` | `signal received(var message)` | 1.0 | |

The message object is `{name, sysid, compid, time, fields}`.

- `time` is the time the app received it, in ms since the epoch.
- `fields` holds the values by the dialect's field names.
  Integers and floats are numbers. 64-bit integers are numbers too, exact below 2^53. `NaN` is kept.
  Arrays are JS arrays. `char[N]` is a string up to the first NUL.
  Extension fields are always present (0 when the sender left them out).

From `Panel.qml`:

```qml
    MessageSubscription {
        id: hud
        name: "VFR_HUD"   // sysid 0 = active vehicle, compid 1 = its autopilot, latest value up to 20 Hz
        property var fields: ({})
        property int count: 0
        onReceived: message => { fields = message.fields; count += 1 }
    }
```

From `Background.qml`:

```qml
    property MessageSubscription vfrHud: MessageSubscription {
        name: "VFR_HUD"
        sysid: -1    // every known vehicle
        every: true  // every message, not only the latest one
        onReceived: message => Shared.vfrHudCount += 1
    }
```

## What changes between API versions

Within one major version, members are only added. None is removed, and none changes its meaning, so a 1.0 plugin runs unchanged in a 1.1 app.
1.0 is the first plugin API.
