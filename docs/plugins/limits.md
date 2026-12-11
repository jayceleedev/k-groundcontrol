Plugin API 1.1

# Limits

## What the limits do

Your plugin runs inside the app's process with the rights of the user who runs the app.
The app treats it as trusted code, like a program the user installs.

The rules below keep a plugin away from the app's objects, settings and sends, keep its network on https, and stop an endless script.
They help a plugin that means no harm, and they keep the app's own actions safe from its mistakes.
They are not a sandbox: a plugin written to do harm can still do what "Known gaps" lists.

## Imports

Of the Qt modules, only the ones listed here can be imported (the same lists as in `ui.md`).

- Promised: `QtQuick`, `QtQuick.Controls`, `QtQuick.Layouts`, `QtQuick.Shapes`, `QtQuick.Effects` and `QtQml`.
- Also allowed, but not promised: `QtQuick.Controls.Basic`, `QtQuick.Controls.Basic.impl`, `QtQuick.Controls.impl`, `QtQuick.Templates` and `QtQml.Models`.
- Refused: every other Qt module, even when the app itself uses it.
  That includes `QtGraphs`, `QtLocation`, `QtPositioning`, `QtQuick.Dialogs`, `QtQuick3D`, the other Controls styles, `QtQuick.LocalStorage`, `Qt.labs.folderlistmodel`, `Qt.labs.settings`, `QtCore`, `QtQml.WorkerScript` and any module a later app version ships.

Every `Kgc.*` module other than `Kgc.Ui` and `Kgc.Addon` is refused too.
Imports of your own files and folders follow "Files" below.

- A refused import gives the problem `Module not available to plugins: <url>`, and the file does not load.
- A `qmldir` in your folder whose `module` line names a module starting with `Qt` or `Kgc` (case as written) is refused the same way; `<url>` is that `qmldir`.
  The app process already has types under such names.
  The QML files of that folder, and the files that import it, do not load.
  Give your module another name, or leave the `module` line out as the `qmldir` of example 1 does.
  The folder scan and the install (app 0.8.2) do not check this line.

From `qmldir`:

```
singleton Shared 1.0 Shared.qml
```

## Files

- Code (QML, JavaScript, `qmldir`) and images are loaded only from your folder.
  `../`, `%2e%2e`, `//` and `./` are resolved before the check. A file outside gives `File outside the plugin folder refused: <url>`.
- A `qmldir` with a `plugin` or `optional plugin` line, or one longer than 64 KiB, gives `Native qmldir refused: <path>`.
  Qt reads the whole file; the app looks at the first 64 KiB.
- `XMLHttpRequest` cannot read or write local files.
- Folders with links, native code or precompiled QML/JS files (`.qmlc`, `.jsc`, `.mjsc`) are not loaded.
- The app never runs precompiled code.
  Qt looks for `<file name>c` next to any QML or JavaScript file it loads, whatever the extension (`Part.view` → `Part.viewc`).
  So the app turns Qt's QML cache files off for the whole process (`QML_DISK_CACHE=aot`), and your files are always compiled from their source.
- Qt itself still lets a plugin write files and read images elsewhere (Known gaps (1) and (2)).
- Qt Quick keeps decoded images per process by their URL, unused ones for about 30 s.
  After an image file of your plugin changes (an update, a rollback, or your own edit followed by "Reload (다시 읽기)"), the same `source` URL can still show the old picture.
  Add a query that changes with the file, such as `source: "chart.png?v=2"`.

## Network

- `XMLHttpRequest` and `Image` reach **https** only.
  http, ftp, file and data are refused (`Request refused: <url>`).
- Every request carries `User-Agent: K-GroundControl/<app version> plugin/<id>`.
- Redirects go only to equally safe addresses.
- Remote QML and JavaScript code is never loaded.
- Companion computers that speak only http are out of reach.

## Fonts

`FontLoader`, or any other way of adding a font, is not available.
A font your plugin adds is removed from the app at once, and your text falls back to the app's fonts.
Your `FontLoader` reports `Ready` with an empty `name`. The app log gets `Plugin font removed: <family>`; it is not a problem.

Fonts belong to the whole app process.
A font named like the app's theme font (`Noto Sans KR`) or like an installed font replaced the glyphs of the app's own text, in open windows and in new ones, even after the plugin was gone.
Use `Theme.fontFamily` and `Theme.monoFamily`.

## Opening URLs

`Qt.openUrlExternally`:

- https and http → the browser.
- Your own folder and folders inside it → the file manager.
- Other folders → refused (`File outside the plugin folder refused: <url>`).
- Files → refused (`Opening files is not available to plugins: <url>`).
- Other schemes (`mailto:`, `data:` …) → refused (`Request refused: <url>`).

## Windows, focus and shortcuts

Windows:

- Showing a `Window` or `ApplicationWindow` hides it at once and stops your plugin (`Windows are not available to plugins: stopped`).
- Native menus are off in the whole app, so a `Menu` with `popupType: Popup.Native` stays inside your panel window like every other popup.
  On Windows a native menu would open anywhere on the screen, outside every window guard.
- Your panel window's modality is reset to non-modal.
- Focus taken without a click inside your panel goes back to the app, and key presses made in that moment go to the app.
  Taking it does not cancel an app button the user is holding.
- While an app dropdown, dialog or toast covers your panel, your panel loses keyboard focus. It gets it back only when the user clicks it.

Shortcuts:

- `Shortcut` and `Action` shortcuts fire only while your panel has keyboard focus, and only with the default context `Qt.WindowShortcut`.
- `Qt.ApplicationShortcut` and shortcuts in a background part never fire.
- A key the app also uses (Space, Escape, Ctrl+S …) fires neither while your panel has focus, because Qt sees two candidates. Choose other keys.
- While your panel is open, a key used by an `Action` shortcut or by a button's `&` mnemonic is taken away from app fields: it does nothing there. Use `Shortcut` instead.

## WorkerScript

Using `WorkerScript` stops the plugin (`WorkerScript is not available to plugins: stopped`).
Its thread cannot be interrupted. After the stop its network requests are refused, but the thread can keep a processor core busy until the app exits.

## Not responding

One JavaScript run that keeps the app busy for more than 3 s is interrupted, and the plugin is stopped (`Not responding: stopped after <n> ms`).

The app tries the plugins one at a time:

1. first the plugin whose own QML objects or panel window were receiving an event when the app stopped answering — a `Timer`, input, drawing your panel window, an asynchronous `Loader`;
2. then the plugins the app called most recently (creating a part, delivering a message or a vehicle change, and from API 1.1 calling `done`).

n is 3025–3050 when your plugin is the first one tried, 3200–3225 when it is the second, and 3375–3400 when it is the third.

Code that runs from `Qt.callLater`, a Promise reaction, an `XMLHttpRequest` or `Image` callback or an animation, or after `xhr.send()` in the same handler, carries no such mark.
Other plugins may be tried before yours, and a loop of yours that ends by itself after about 3 s can get another plugin stopped instead.

Only JavaScript can be interrupted.
Work inside Qt itself — the built-in `sort` of a large array, laying out a very long text, decoding a large image, compiling QML — runs to its end while the whole app waits.
A 4-million-item `sort` held the app for 56 s.

- When such a stall started in an event of your plugin's own objects (as above), your plugin is stopped as soon as the app runs again (`Not responding (not interruptible): stopped after <n> ms`).
- When it started on one of the unmarked paths, the app only logs `GUI stall not attributed: <n> ms`. Your plugin keeps running and can stall the app again.

Do heavy work in short pieces started from a `Timer`.

Work in shorter bursts is **not** stopped, even when it keeps the app mostly busy.
The app log gets `GUI busy: …` once a minute, and the user can switch such a plugin off.

While the app waits, its GCS heartbeat waits too (Known gaps (7)).

## Rates and sizes

Problems:

- At most 200 are kept per plugin. The oldest are dropped, but the first load problem of the current load is kept.
- Identical problems are merged with a count.
- At most 20 new ones per 10 s; then `Problems suppressed: <n> in 10 s`.
- A problem's text is cut to 2000 characters and its file to 500, ending in `…`.
- `console.log`, `console.info` and `console.debug` go only to the app log at debug level, 20 lines per 10 s.

Sizes:

- `plugin.json` ≤ 64 KiB.
- Icon SVG (and, from API 1.1, map marker SVG) ≤ 64 KiB and drawn within 200 ms (`manifest.md`).
- Own settings: ≤ 256 keys, ≤ 64 KiB, arrays and objects nested ≤ 32 levels.
- ≤ 64 subscriptions.
- Latest-value delivery: ≤ 20 per second per (message, sysid, compid).
- `every`: ≤ 50 messages per second per plugin. Drops are reported as `Messages dropped: <n> in the last 10 s (<names>)`.

## Sending limits (1.1)

What `sendCommand`, `setMode`, `sendRaw`, `writeParam` and `notify` may do, and the limits of map shapes (`api.md`).

### Commands

The app refuses these commands. A refused command is not sent; `done` gets `status` `"refused"` and the `reason` of this table.

| Number | Command (`MAV_CMD_…`) | `reason` |
|---|---|---|
| 400 | `COMPONENT_ARM_DISARM` | `arming is the app's` |
| 42001 | `SOLO_BTN_FLY_CLICK` | `arming is the app's` |
| 42002 | `SOLO_BTN_FLY_HOLD` | `arming is the app's` |
| 42003 | `SOLO_BTN_PAUSE_CLICK` | `arming is the app's` |
| 5300 | `DO_SET_SAFETY_SWITCH_STATE` | `arming is the app's` |
| 218 | `DO_AUX_FUNCTION` | `arming is the app's` |
| 185 | `DO_FLIGHTTERMINATION` | `ends the flight` |
| 208 | `DO_PARACHUTE` | `ends the flight` |
| 209 | `DO_MOTOR_TEST` | `motor control` |
| 223 | `DO_ENGINE_CONTROL` | `motor control` |
| 310 | `ACTUATOR_TEST` | `motor control` |
| 420 | `INJECT_FAILURE` | `motor control` |
| 241 | `PREFLIGHT_CALIBRATION` | `setup page` |
| 242 | `PREFLIGHT_SET_SENSOR_OFFSETS` | `setup page` |
| 243 | `PREFLIGHT_UAVCAN` | `setup page` |
| 42424 | `DO_START_MAG_CAL` | `setup page` |
| 42425 | `DO_ACCEPT_MAG_CAL` | `setup page` |
| 42426 | `DO_CANCEL_MAG_CAL` | `setup page` |
| 42429 | `ACCELCAL_VEHICLE_POS` | `setup page` |
| 42004 | `FIXED_MAG_CAL` | `setup page` |
| 42005 | `FIXED_MAG_CAL_FIELD` | `setup page` |
| 42006 | `FIXED_MAG_CAL_YAW` | `setup page` |
| 311 | `CONFIGURE_ACTUATOR` | `setup page` |
| 246 | `PREFLIGHT_REBOOT_SHUTDOWN` | `setup page` |
| 500 | `START_RX_PAIR` | `setup page` |
| 212 | `DO_AUTOTUNE_ENABLE` | `setup page` |
| 245 | `PREFLIGHT_STORAGE` | `storage` |
| 526 | `STORAGE_FORMAT` | `storage` |
| 2510 | `LOGGING_START` | `storage` |
| 2511 | `LOGGING_STOP` | `storage` |
| 42650 | `FLASH_BOOTLOADER` | `firmware` |
| 42700 | `DEBUG_TRAP` | `firmware` |
| 176 | `DO_SET_MODE` | `use setMode` |
| 17 | `NAV_LOITER_UNLIM` | `use setMode` |
| 92 | `NAV_GUIDED_ENABLE` | `use setMode` |
| 34 | `DO_ORBIT` | `use setMode` |
| 35 | `DO_FIGURE_EIGHT` | `use setMode` |
| 186 | `DO_CHANGE_ALTITUDE` | `use setMode` |
| 262 | `DO_SET_STANDARD_MODE` | `use setMode` |
| 180 | `DO_SET_PARAMETER` | `use writeParam` |
| 22 | `NAV_TAKEOFF` | `fly action` |
| 84 | `NAV_VTOL_TAKEOFF` | `fly action` |
| 21 | `NAV_LAND` | `fly action` |
| 85 | `NAV_VTOL_LAND` | `fly action` |
| 20 | `NAV_RETURN_TO_LAUNCH` | `fly action` |
| 23 | `NAV_LAND_LOCAL` | `fly action` |
| 24 | `NAV_TAKEOFF_LOCAL` | `fly action` |
| 192 | `DO_REPOSITION` | `fly action` |
| 193 | `DO_PAUSE_CONTINUE` | `fly action` |
| 300 | `MISSION_START` | `mission owns the current item` |
| 224 | `DO_SET_MISSION_CURRENT` | `mission owns the current item` |
| 189 | `DO_LAND_START` | `mission owns the current item` |
| 188 | `DO_RETURN_PATH_START` | `mission owns the current item` |
| 601 | `DO_JUMP_TAG` | `mission owns the current item` |
| 191 | `DO_GO_AROUND` | `mission owns the current item` |
| 179 | `DO_SET_HOME` | `home is the app's` |
| 43003 | `EXTERNAL_POSITION_ESTIMATE` | `navigation setup` |
| 42007 | `SET_EKF_SOURCE_SET` | `navigation setup` |
| 611 | `DO_SET_GLOBAL_ORIGIN` | `navigation setup` |
| 43005 | `SET_HAGL` | `navigation setup` |
| 207 | `DO_FENCE_ENABLE` | `geofence` |
| 42651 | `BATTERY_RESET` | `battery state` |
| 42701 | `SCRIPTING` | `onboard scripts` |
| 511 | `SET_MESSAGE_INTERVAL` | `stream managed by the app` or `bad parameter`, only when it breaks the rules below |

- Numbers outside the app's pinned MAVLink dialect → `unknown command`.
- `SET_MESSAGE_INTERVAL` (511): `param1` must be a whole number with 0 ≤ `param1` < 2^32, `param2` −1, 0 or at least 100 000 µs (10 Hz or slower), `param3`–`param7` 0 (`COMMAND_INT`: `param3`, `param4`, `x`, `y`, `z` 0), else `bad parameter`.
  A message the app reads (the table below) → `stream managed by the app`.
- At most 16 different autopilot streams per plugin and vehicle (`rate limit`).
  All of them are set back to their default (`param2` 0) whenever your plugin stops (panel closed for a panel-only plugin, off, Reload, a stop by the app, removal, update, rollback, app exit).
  A stream that another running plugin also changed on that vehicle is set back by the last of them to stop.
  At app exit each is sent once without waiting for the acknowledgement, and not at all when the link is already closed; a frame handed to a closing link can still be lost.
  The ones of a plugin that stopped shortly before the exit and were still waiting to go out are sent at exit the same way.
  A restore whose acknowledgement arrives in the last event-loop turn before a running plugin's exit stop can be sent once more at exit (the same interval 0, harmless).
  Intervals set on other components are not recorded or set back.
- On ArduPilot the app asks for its telemetry streams when a vehicle appears (5 rounds, 500 ms apart) and again every time the vehicle's link comes back; each round sets every message in those streams back to the stream rate.
  An interval you set in the first 3 s or so after the vehicle appears, or before a link loss, falls back (`VFR_HUD` to 4 Hz, for example).
  Set your intervals about 3 s after the vehicle appears, and again about 3 s after its link comes back (the `link` state, `api.md`).
  A disconnect and connect by the user makes a new vehicle: the streams you changed on the old one are forgotten and not set back.
- Streams you speed up share the link with the app's telemetry.
  The 10 Hz floor and the 16-stream limit reduce how much they can push it out, but they do not prevent it: when the streams on a link exceed its share, PX4 slows every stream, the app's included, by the same factor.

Messages the app reads (`SET_MESSAGE_INTERVAL` for these → `stream managed by the app`):

| Id | Message |
|---|---|
| 0 | `HEARTBEAT` |
| 1 | `SYS_STATUS` |
| 22 | `PARAM_VALUE` |
| 24 | `GPS_RAW_INT` |
| 30 | `ATTITUDE` |
| 33 | `GLOBAL_POSITION_INT` |
| 42 | `MISSION_CURRENT` |
| 46 | `MISSION_ITEM_REACHED` |
| 87 | `POSITION_TARGET_GLOBAL_INT` |
| 148 | `AUTOPILOT_VERSION` |
| 242 | `HOME_POSITION` |
| 245 | `EXTENDED_SYS_STATE` |
| 253 | `STATUSTEXT` |
| 360 | `ORBIT_EXECUTION_STATUS` |

Commands that move the vehicle (the list below) are refused (`busy`) while an app flight or mission action runs, and (`app action`) while the vehicle is still in the RTL or Land modes of the app's last action ("Modes, parameters, notifications, shapes" below).
The ones still waiting end `cancelled` (`app action`) when such an action starts.

| Number | Command (`MAV_CMD_…`) |
|---|---|
| 16 | `NAV_WAYPOINT` |
| 18 | `NAV_LOITER_TURNS` |
| 19 | `NAV_LOITER_TIME` |
| 30 | `NAV_CONTINUE_AND_CHANGE_ALT` |
| 31 | `NAV_LOITER_TO_ALT` |
| 32 | `DO_FOLLOW` |
| 33 | `DO_FOLLOW_REPOSITION` |
| 36 | `NAV_ARC_WAYPOINT` |
| 80 | `NAV_ROI` |
| 81 | `NAV_PATHPLANNING` |
| 82 | `NAV_SPLINE_WAYPOINT` |
| 83 | `NAV_ALTITUDE_WAIT` |
| 93 | `NAV_DELAY` |
| 94 | `NAV_PAYLOAD_PLACE` |
| 95 | `NAV_LAST` |
| 115 | `CONDITION_YAW` |
| 178 | `DO_CHANGE_SPEED` |
| 194 | `DO_SET_REVERSE` |
| 195 | `DO_SET_ROI_LOCATION` |
| 196 | `DO_SET_ROI_WPNEXT_OFFSET` |
| 197 | `DO_SET_ROI_NONE` |
| 201 | `DO_SET_ROI` |
| 205 | `DO_MOUNT_CONTROL` |
| 213 | `NAV_SET_YAW_SPEED` |
| 3000 | `DO_VTOL_TRANSITION` |
| 43000 | `GUIDED_CHANGE_SPEED` |
| 43001 | `GUIDED_CHANGE_ALTITUDE` |
| 43002 | `GUIDED_CHANGE_HEADING` |

- At most 8 commands waiting per plugin and vehicle, 1.2 s × 2 tries.
- `SET_MESSAGE_INTERVAL` (511) and `REQUEST_MESSAGE` (512) to the autopilot: one at a time per vehicle for all plugins together (`busy`), 1.2 s × 2 tries.
- A COMMAND_ACK names the command number it answers, not the request, so the app matches acknowledgements by number.
  When two plugins send the same command number to the same component at the same time, one acknowledgement can end both.
  Your 511 or 512 to the autopilot waits in the same queue as the app's own 512 (sent when a vehicle appears) and, on ArduPilot, the app's own 511 (sent when a vehicle appears, when its link comes back and when the flight state stops arriving), so it can also end with the acknowledgement of the app's own command of the same number.
- Command frames count in your byte budget ("Raw messages" below).
- Because of plugins, the app's first command of a flight or mission action leaves up to about 3.6 s late (`api.md`, Sending).

### Raw messages

`sendRaw` sends only these messages. Others → `not allowed`.

| Message | Id | Target fields | Largest frame (B) | Use |
|---|---|---|---|---|
| `GPS_RTCM_DATA` | 233 | no | 194 | RTK corrections (whole RTCM3 frames only; frames over 720 B are sent in 180 B pieces, below) |
| `GIMBAL_MANAGER_SET_ATTITUDE` | 282 | yes | 47 | gimbal |
| `GIMBAL_MANAGER_SET_PITCHYAW` | 287 | yes | 35 | gimbal |
| `GIMBAL_MANAGER_SET_MANUAL_CONTROL` | 288 | yes | 35 | gimbal |
| `DIGICAM_CONTROL` | 155 | yes | 25 | older cameras (ardupilotmega) |
| `NAMED_VALUE_FLOAT` | 251 | no | 30 | companion computer values |
| `NAMED_VALUE_INT` | 252 | no | 30 | companion computer values |
| `DEBUG` | 254 | no | 21 | companion computer values |
| `DEBUG_VECT` | 250 | no | 42 | companion computer values |
| `DEBUG_FLOAT_ARRAY` | 350 | no | 264 | companion computer values |
| `TUNNEL` | 385 | yes | 145 | companion computer data (`payload_type` 0 or at least 32768, below) |
| `PLAY_TUNE` | 258 | yes | 244 | sound |
| `PLAY_TUNE_V2` | 400 | yes | 266 | sound |
| `LED_CONTROL` | 186 | yes | 41 | lights |

- `TUNNEL` only with `payload_type` 0 or at least 32768 (the registered types are pass-through channels to devices such as ESCs), else `field payload_type: out of range`.
- `GPS_RTCM_DATA` only when its `data` holds whole RTCM3 frames (start byte 0xD3, 10-bit length, CRC-24Q), else `field data: out of range`.
  - `len` above 180 → `field len: out of range`.
  - Fragments must come in order 0, 1, 2, 3 of one sequence id, else `field flags: out of range`.
    They are held until the message is complete and checked then: each held fragment's call returns `{ok: true}` and nothing is sent yet, and the last fragment's result is the result of the whole message.
    A message that is an exact multiple of 180 bytes ends with an empty fragment (one of 720 bytes ends with its fourth fragment).
  - A frame longer than 720 bytes is sent as consecutive unfragmented messages of 180 bytes, the last one shorter, as QGroundControl does.
    They are held like fragments, each call returns `{ok: true}`, and when the frame is complete and its CRC-24Q is right they all go out in order (a wrong CRC-24Q or more bytes than the frame → `field data: out of range`).
    While pieces of a long frame are held, every unfragmented message is taken as the frame's rest, so a message shorter than 180 bytes before the frame is complete, or a whole frame sent in between, ends the held frame with `field data: out of range` too.
  - A frame of 181 to 720 bytes must be sent in fragments (its first 180 bytes alone in an unfragmented message are refused).
  - Held pieces that something else interrupts (a new fragment 0, an unfragmented message while fragments are held, a fragment while pieces of a long frame are held) are dropped with the problem `Message refused: GPS_RTCM_DATA (field flags: out of range)`, and the new message is handled as usual.
- At most 2048 frame bytes per second per plugin and 3072 for all plugins together, command frames included (`rate limit`).

### Modes, parameters, notifications, shapes

- Modes: 1 mode change per 2 s per plugin and vehicle; none while a command sequence runs on that vehicle (`busy`); none for 30 s after an app flight or mission action ended, or while the vehicle is still in the RTL or Land modes of that action, including the QRTL or QLAND an ArduPlane quadplane's RTL switches to by itself (`app action`).
- Parameters: 2 parameter writes per s per plugin and vehicle; none while the app's parameter panel reads or writes parameters, or reboots that vehicle, from its reboot command until the link comes back (`busy`, `api.md`).
- Notifications: 1 notification per 2 s per plugin, counted again from the start when your plugin starts again (Reload, off and on); about 40 Korean or 60 English characters of it shown; control and format characters and line or paragraph separators in it shown as spaces.
  The app does not limit the length of the text: the toast shows what fits, and the app log carries the whole text.
- Shapes: ≤ 200 shapes, ≤ 5000 points, ≤ 10 redraws per s, width ≤ 10 px, radius ≤ 100 000 m.

## Not offered

- Arming and disarming, take-off, landing, return, emergency stop and mission start
- Mission editing and transfer
- A file API (beyond loading your own folder)
- Serial, TCP and UDP sockets
- Starting programs

## Known gaps

The app cannot prevent these inside its own process.

1. `TextEdit`/`TextArea` `textDocument.saveAs(url)`, `Canvas.save(path)` and the `saveToFile(path)` of `grabToImage()` write any file the user may write, inside or outside your folder, other plugins' files included. Qt gives no per-engine hook.
2. Images anywhere on disk can be read by `Canvas.loadImage` (with `getImageData`) and drawn by rich text `<img>` when the address is written out as an absolute `file:` string. `Qt.resolvedUrl` and every other path are checked. With https allowed, their pixels could leave the machine.
3. `TextEdit`/`TextInput` `paste()` and `copy()` read and replace the system clipboard without any user action.
4. `Qt.application.arguments` shows the app's command line. `Qt.inputMethod` shows where the cursor is in an app field. No app objects are reachable through them.
5. `Qt.application` name, version, organization, domain and display name, and the `Qt.styleHints` values `showShortcutsInContextMenus`, `contextMenuTrigger`, `useHoverEffects`, `mouseQuickSelectionThreshold`, `toolTipWakeUpDelay` and `colorScheme`, can be assigned. They belong to the whole app, so the app sets them back at once (the colour scheme back to following the system) and logs `Plugin changed app identity: <property>`. A changed value stayed after the plugin was gone.
6. Your plugin shares the app's process: a defect in Qt or running out of memory ends the whole app. A 100 ms timer keeping 4-million-item arrays grew the process by about 0.9 GB in 3 s.
7. While your code keeps the app busy, the app's GCS heartbeat to the vehicles stops too: from 3.0 s until the watchdog acts (the times are under "Not responding"), and longer when the work cannot be interrupted. A vehicle whose GCS failsafe timeout is shorter (ArduPilot `FS_GCS_TIMEOUT`, default 5 s, as low as 2 s) can enter its GCS failsafe.
8. Bursts shorter than 3 s are not stopped, and Qt's own work is never interrupted. A stall inside Qt's own work that starts outside the events of your plugin's own objects (`Qt.callLater`, Promise reactions, network and image callbacks, animations) stops no plugin, while a JavaScript loop there may first get other plugins interrupted. Under the app's trust model this is a documented limit, not a guarantee ("Not responding" above).
9. A key the app also uses does nothing while your panel has focus ("Windows, focus and shortcuts" above).
