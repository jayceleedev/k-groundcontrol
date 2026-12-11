Plugin API 1.1

# The plugin API (`Kgc.Addon`)

The tables below are the promise of the plugin API.
The "Since" column gives the API version that added the member.

The code snippets come from the two example plugins.
`Panel.qml` and `Background.qml` are files of example 1, `examples/plugins/vehicle-glance/` (API 1.0).
`sitl-tools/Panel.qml` and `sitl-tools/Layer.qml` are files of example 2, `examples/plugins/sitl-tools/` (API 1.1).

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
| `notify` | `bool notify(string text, string level = "info")` | 1.1 | toast "`<plugin name>: <text>`" (control and format characters and line or paragraph separators in `text` are shown as spaces); `level` `"info"` or `"warning"`; `false` when called again within 2 s, when `text` is empty or blank (after that replacement), or when `level` is neither |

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
| `modes` | `readonly property list<string> modes`, `modesChanged()` | 1.1 | mode names this vehicle offers |
| `setMode` | `void setMode(string name, function done)` | 1.1 | `done({status, reason})` |
| `sendCommand` | `void sendCommand(var command, function done)` | 1.1 | `done({status, result, reason})` |
| `sendRaw` | `var sendRaw(string name, var fields, int targetCompid = 1)` | 1.1 | returns `{ok, reason}` at once |
| `param` | `var param(string name)` | 1.1 | `{known: true, value, type}` or `{known: false}`; `type` = `MAV_PARAM_TYPE` number (e.g. 6 INT32, 9 REAL32); from what the app already holds, nothing is sent |
| `paramsReady` | `readonly property bool paramsReady`, `paramsReadyChanged()` | 1.1 | the app has the vehicle's parameter list |
| `paramChanged` | `signal paramChanged(string name)` | 1.1 | a value the app holds changed (a new value from the vehicle, or a write); an unsaved edit in the app's parameter panel or newly loaded parameter descriptions do not count; it comes after the app has handled the message, never inside it |
| `writeParam` | `void writeParam(string name, real value, function done)` | 1.1 | `done({status, reason})` |

Each property that changes has exactly one change signal, named after it (`sysid` never changes): `activeChanged`, `firmwareChanged`, `firmwareVersionChanged`, `vehicleClassChanged`, `componentsChanged`, `<name>Changed` for the eight state objects, and from API 1.1 `modesChanged` and `paramsReadyChanged`.
There are no other names: there is no `capabilitiesChanged` and no `classChanged`.
`paramChanged(name)` (1.1) is not the change signal of a property: it names the parameter whose value changed.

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

Reading a parameter (1.1) asks the vehicle nothing; read it again when `paramChanged` or `paramsReadyChanged` arrives.

From `sitl-tools/Panel.qml`:

```qml
    function readAltitude() {
        altitude = root.vehicle ? root.vehicle.param(altitudeParam) : {known: false}
    }

    onVehicleChanged: readAltitude()
    Connections {
        target: root.vehicle
        function onParamChanged(name) { if (name === root.altitudeParam) root.readAltitude() }
        function onParamsReadyChanged() { root.readAltitude() }
    }
```

From `sitl-tools/Panel.qml`:

```qml
            KeyValueRow { objectName: "toolsModes"; width: parent.width; label: "Modes"; value: root.vehicle ? root.vehicle.modes.length + " (" + root.vehicle.arming.modeName + " now)" : "–" }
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

## Sending (1.1): commands, modes, raw messages, parameters

- The app shows no hold-to-confirm for your commands, mode changes, messages or parameter writes, and it never lets a plugin arm, disarm, take off, land, return, stop in an emergency or start a mission.
  When an action in your panel needs the user's confirmation, ask for it there (for example with `HoldToConfirm`).
- `sendCommand(command, done)`: `command = {command, param1, …, param7, targetCompid, form, frame, x, y, z}`.
  `command` is the `MAV_CMD` number; `targetCompid` defaults to 1; `form` is `"long"` (COMMAND_LONG, default) or `"int"` (COMMAND_INT, then `x`, `y` are int32 such as degrees × 1e7, `z` is a float and `frame` is a `MAV_FRAME`).
  A missing `param` is 0, and the `frame` of `"int"` defaults to `MAV_FRAME_GLOBAL` (0).
  Only numbers of the app's pinned dialect that are not on the app's refuse list are sent (refuse list in `limits.md`); a component that is neither 0, 1 nor in `components` is refused (`component unknown`).
  Each command waits 1.2 s for its COMMAND_ACK and is sent once more (about 2.4 s at most); `MAV_RESULT_IN_PROGRESS` (5) restarts the wait.
  Your commands to one vehicle go out one at a time (at most 8 waiting) and their frames count in your byte budget (`rate limit`, `limits.md`).
  Commands that move the vehicle are refused (`busy`) while one of the app's flight or mission actions is running, and (`app action`) while the vehicle is still in the RTL or Land modes of the app's last action (the same hold as for `setMode` below).
  When the user starts such an action, every command of yours still waiting for that vehicle ends `cancelled` (`app action`), so only a frame already on its way can reach the vehicle after the app's first command.
- `SET_MESSAGE_INTERVAL` (511) and `REQUEST_MESSAGE` (512) to the autopilot (component 0 or 1) wait in the vehicle's own queue with the app's commands: one at a time for all plugins together (another one meanwhile, or while the app is setting a stopped plugin's streams back, is refused, `busy`).
  When the user presses emergency stop or disarm, one that was sent and is waiting for its acknowledgement ends `cancelled` (`app action`); one not yet sent goes out after the app's command.
  511 has its own rules (`limits.md`): a whole `param1`, an interval of −1, 0 or at least 100 000 µs, the other parameters 0, at most 16 different streams.
  Whenever your plugin stops, for any reason (its panel closed for a panel-only plugin, switched off, reloaded, stopped by the app, removed, updated or rolled back, or the app exits), the app sets every autopilot stream you changed back to its default — except a stream that another running plugin also changed on that vehicle, which the last of you to stop sets back.
  At app exit each one is sent once, without waiting for its acknowledgement (app log `Plugin stream restored: …, sent`), and not at all when the link is already closed (`…, no link`); a frame handed to a link that closes at that moment can still be lost.
  This includes the ones of a plugin that stopped shortly before the exit and were still waiting to go out.
  A restore whose acknowledgement arrives in the last event-loop turn before a running plugin's exit stop can be sent once more at exit (the same interval 0, harmless).
  Intervals you set on other components stay as you left them.
  On ArduPilot the app asks for its telemetry streams when a vehicle appears (5 rounds, 500 ms apart) and again every time the vehicle's link comes back, and each round sets every message in those streams back to the stream rate: an interval you set in the first 3 s or so after the vehicle appears, or before a link loss, falls back (`VFR_HUD` to 4 Hz, for example).
  Set your intervals about 3 s after the vehicle appears, and again about 3 s after its link comes back (watch the `link` state: `lost` turns back to `false`).
  When the user disconnects and connects again, the app makes a new vehicle; the streams you changed on the old one are forgotten and not set back.
- Because of plugins, the first command of the app's flight or mission action leaves up to about 3.6 s late: a plugin mode change already sent and waiting for its acknowledgement (1.2 s, no retry) plus one plugin 511/512 waiting behind it (two tries, 2.4 s).
  A plugin mode change not yet sent is withdrawn and never sent, and all other plugin commands use queues of their own.
- `setMode(name, done)`: `name` from `modes`; modes that follow the pilot's sticks only on the ground (`mode needs landed vehicle`); refused while any app or plugin command sequence runs on that vehicle (`busy`); at most one change per 2 s per plugin and vehicle (`rate limit`); refused for 30 s after an app flight or mission action ended, and while the vehicle is still in the RTL or Land modes of the app's last action — including the QRTL or QLAND an ArduPlane quadplane's RTL switches to by itself; a mode outside them, chosen on the remote control or by the vehicle, ends that hold (`app action`).
  The mode command is sent once (no retry; 1.2 s for its acknowledgement).
  When the user starts a flight or mission action meanwhile, yours ends with `cancelled`, `app action`: if it was not sent yet it is never sent, and if it was, the app's command is still the last one the vehicle gets.
- `sendRaw(name, fields, targetCompid)`: only the messages of the allow-list in `limits.md`; `target_system` is always this vehicle, `target_component` = `targetCompid` (a whole number 0–255, otherwise `field targetCompid: not a number`, `not an integer` or `out of range`); missing fields are 0; sent as the app (system 255, component 190); bytes per second limited, shared with your commands (`rate limit`); a field that cannot be packed gives `field <name>: <error>`; `TUNNEL` and `GPS_RTCM_DATA` have content rules (`limits.md`).
- `writeParam(name, value, done)`: refused while this vehicle is armed (`armed`), while the app's parameter panel reads or writes parameters, or holds an unsaved edit of the same name, or another plugin write runs (`busy`), above 2 writes per second per plugin and vehicle (`rate limit`); unknown name `parameter unknown`, read-only `read-only parameter`; no backup file is made (the app's own parameter writes make one).
  It is also refused (`busy`) from the moment the app's parameter panel sends its reboot command to this vehicle until the vehicle refuses it or the link comes back after the reboot; when the link does not drop after an accepted or unanswered reboot command, until the user connects again.

From `sitl-tools/Panel.qml`:

```qml
            ActionButton {
                objectName: "toolsLoiter"
                text: "Mode LOITER"
                onClicked: root.vehicle.setMode("LOITER", result => root.show("setMode LOITER", result))
            }
```

From `sitl-tools/Panel.qml`:

```qml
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
```

From `sitl-tools/Panel.qml`:

```qml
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
```

## Results: status, result, reason

`setMode` and `writeParam` call `done({status, reason})`, `sendCommand` calls `done({status, result, reason})`, and `sendRaw` returns `{ok, reason}` at once.

| `status` | Meaning | `result` |
|---|---|---|
| `"accepted"` | COMMAND_ACK `MAV_RESULT_ACCEPTED` (0) | 0 |
| `"denied"` | `TEMPORARILY_REJECTED` (1), `DENIED` (2), `NOT_IN_CONTROL` (10) | 1, 2, 10 |
| `"failed"` | `UNSUPPORTED` (3), `FAILED` (4), `COMMAND_LONG_ONLY` (7), `COMMAND_INT_ONLY` (8), `COMMAND_UNSUPPORTED_MAV_FRAME` (9), any result above 10; no link; vehicle gone | that number, or -1 |
| `"timedOut"` | no COMMAND_ACK after the retry | -1 |
| `"cancelled"` | `CANCELLED` (6); ended by an app action | 6 or -1 |
| `"refused"` | the app refused before sending; `reason` says why | -1 |

`reason` (English, `""` when accepted): `arming is the app's`, `ends the flight`, `motor control`, `setup page`, `storage`, `navigation setup`, `battery state`, `onboard scripts`, `firmware`, `use setMode`, `use writeParam`, `fly action`, `mission owns the current item`, `home is the app's`, `geofence`, `stream managed by the app`, `bad parameter`, `unknown command`, `app action`, `armed`, `busy`, `vehicle unknown`, `vehicle gone`, `component unknown`, `not allowed`, `field <name>: <error>`, `rate limit`, `mode unknown`, `mode needs landed vehicle`, `parameter unknown`, `read-only parameter`, `no link`.

The `reason` of each refused command number is in the refuse list of `limits.md` (Sending limits).
Every refusal is also a problem (`Command refused: …`, `Message refused: …`, `Parameter write refused: …`, merged when repeated).

`done` is always called later from the app's event loop, never inside your call and never inside the app's own handling of a vehicle message.
A `done` callback that throws becomes the problem `Callback error: <message>` with its file and line; the plugin keeps running.
When your plugin stops (panel closed for a panel-only plugin, Reload, off, stop) results still on the way are dropped; a 511/512 already in the vehicle's queue still goes out.
When the vehicle disconnects, your commands, mode changes and parameter writes that are still running all end `failed` (`vehicle gone`) before that `AddonVehicle` goes away.

From `sitl-tools/Panel.qml`:

```qml
    function show(what, result) {
        let text = what + " → " + (result.status !== undefined ? result.status : (result.ok ? "ok" : "not ok"))
        if (result.result !== undefined && result.result >= 0) text += " (" + result.result + ")"
        if (result.reason) text += ", " + result.reason
        lines = [text].concat(lines).slice(0, 8)
        console.log(text)
    }
```

## Notifications (1.1)

The toast shows "`<plugin name>: <text>`" in the band at the top of the map area for 6 s, outside your panel.
A newer one (from any plugin) replaces the one shown; warning toasts carry the warning dot.

- The name and the text are shown as plain text (no rich text, no images; `%1`-like sequences are shown as typed).
- Control and format characters and line or paragraph separators in the text (a line break, U+200B, U+202E, U+2028 …) are shown as spaces.
- The band is narrow: two lines at most, then the rest is cut with `…`. About 40 Korean or 60 English characters of your text fit after a short name, a few fewer for a warning or a long plugin name. Keep notifications short.
  The app does not limit the length of `text`: the toast shows what fits, and the app log line `Plugin notification: <id>, <level>, <text>` carries the whole text.
- More than one per 2 s → `false` and the problem `Notification dropped: more than one per 2 s`.
  The 2 s are counted from your last notification that returned `true` (also one that no map showed), and the count starts afresh when your plugin starts again (Reload, off and on).

From `sitl-tools/Panel.qml`:

```qml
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
```

## `MapShapes` (1.1)

`MapShapes` is the root of your `mapLayer` file (`manifest.md`, `lifetime.md`). Its `property var shapes` is a list of objects:

- `{kind: "circle", center: {lat, lon}, radiusM, color, fill, width}`
- `{kind: "line", path: [{lat, lon}, …], color, width}`
- `{kind: "polygon", path: [{lat, lon}, …], color, fill, width}`
- `{kind: "marker", at: {lat, lon}, icon: "<relative .svg in your folder>", text, color}`

The rules:

- `color`/`fill` = a promised Theme colour name (`ui.md`, e.g. `"accent"`) or `"#rrggbb"`/`"#aarrggbb"`.
  Without `fill` a shape is not filled, and without `icon` a marker has no picture; an explicit `fill: ""` or `icon: ""` is the same as leaving the key out.
- `width` in px, at most 10; `radiusM` at most 100 000; at most 200 shapes and 5000 points; redrawn at most 10 times per second.
- Drawn above the mission and under the vehicles; no taps.
- A marker `icon` is turned into a picture the first time it is used, like your plugin icon (`manifest.md`: 64 KiB, 200 ms).
  Until that picture is ready, and when it is refused (`Icon refused: <file>`), the marker is drawn without its icon. Marker `text` is plain text.
- The value `shapes` has when the layer is created is drawn too; when your plugin stops, its shapes disappear.
- A bad entry is skipped and one problem `Map shape <n>: <error>` is recorded.
- `MapShapes` has no default property: hold `Timer` and `MessageSubscription` objects in properties (`lifetime.md`, Map layer).

From `sitl-tools/Layer.qml`:

```qml
MapShapes {
    readonly property var vehicle: Addon.activeVehicle
    readonly property real homeLat: vehicle ? vehicle.position.homeLatDeg : NaN
    readonly property real homeLon: vehicle ? vehicle.position.homeLonDeg : NaN

    shapes: Number.isFinite(homeLat) && Number.isFinite(homeLon)
            ? [{kind: "circle", center: {lat: homeLat, lon: homeLon}, radiusM: 50, color: "accent", fill: "#332563eb", width: 2}]
            : []
}
```

## What changes between API versions

Within one major version, members are only added. None is removed, and none changes its meaning, so a 1.0 plugin runs unchanged in a 1.1 app.
1.0 → 1.1 adds `notify`, `modes`, `setMode`, `sendCommand`, `sendRaw`, `param`, `paramsReady`, `paramChanged`, `writeParam`, `MapShapes` and the `mapLayer` field. Nothing was removed.
