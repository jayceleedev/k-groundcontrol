Plugin API 1.1

# Lifetime: engines, panels, backgrounds and map layers

## One engine per plugin

Your files run in a QML engine of their own.
It is created when it is first needed and destroyed when your plugin stops.

Its root context is empty: the app's objects are not there.
Naming one, such as `shellController`, gives a `ReferenceError` (a problem unless you catch it); only `typeof shellController` gives `"undefined"`.
The singletons of the app's screens are not for plugins either: their `Kgc` modules cannot be imported (`limits.md`, Imports), so naming one gives a `ReferenceError` too.
Of the app's own singletons, only `AddonController` in `Kgc.Addon` can be named.
In your engine it is an empty object without app data (`typeof` gives `"object"`, its members are `undefined`).
Naming it gives the problem `qmlRegisterSingletonType(): "AddonController" is not available because the callback function returns a null pointer.`

## Panel

Your panel is created when the user presses your entry in the left plugin list.
It is destroyed when another centre panel opens (the app's or another plugin's) or when the user presses your entry again.
Switching the left list between "Menu (메뉴)" and "Plugins (플러그인)" does not close it.

A plugin with **only** a panel loses its whole engine when the panel closes. All JS state is gone.
Keep what must survive with `Addon.setSetting`.

A plugin without a panel has an entry too. Pressing it opens App Settings (앱 설정) → "Plugins (플러그인)" with its "Details (자세히)" open.

`Component.onCompleted` runs after your panel root is placed in its window, so `Window.window` is set.
`Component.onDestruction` runs on every release, and own settings written there are kept.

From `Background.qml`:

```qml
    Component.onCompleted: Shared.savedTotal = startTotal
    Component.onDestruction: save()
```

## Background

Your background part is created at app start, right after the main window appears (when the event loop first runs).
It lives until the app exits, until "Reload (다시 읽기)", update, rollback or removal (app 0.8.2), a stop, or the off switch.
It runs whether your panel is open or not.

Its root may be any `QtObject`. It is never shown.
Hold child objects in properties, as example 1 does:

From `Background.qml`:

```qml
    property Timer saver: Timer {
        interval: 10000
        repeat: true
        running: true
        onTriggered: root.save()
    }
```

## Map layer (1.1)

Your map layer part (`mapLayer` in `plugin.json`) is created like the background part: at app start, when the map exists.
It has the same lifetime as the background part.

Its root must be `MapShapes` (`api.md`).
The shapes in its `shapes` are drawn from the moment it is created, and they disappear when your plugin stops.

`MapShapes` has no default property, so you cannot put child objects inside it.
A plugin that has only a map layer holds its `Timer` and `MessageSubscription` objects in properties, for example `property var t: Timer {}` (example 1's background holds its `Timer` the same way).

If the app interrupts your plugin while it creates the background part at start (not responding, `limits.md`), its map layer is not created; normally the plugin is then stopped for not responding, and in a rare case it keeps running without its map layer until it starts again (Reload, off and on).

Example 2 (`examples/plugins/sitl-tools/`) draws a circle around home.

From `sitl-tools/Layer.qml`:

```qml
import QtQml
import Kgc.Addon

// The map layer is data: the app draws these shapes under the vehicles.
MapShapes {
    readonly property var vehicle: Addon.activeVehicle
    readonly property real homeLat: vehicle ? vehicle.position.homeLatDeg : NaN
    readonly property real homeLon: vehicle ? vehicle.position.homeLonDeg : NaN

    shapes: Number.isFinite(homeLat) && Number.isFinite(homeLon)
            ? [{kind: "circle", center: {lat: homeLat, lon: homeLon}, radiusM: 50, color: "accent", fill: "#332563eb", width: 2}]
            : []
}
```

## Sharing state

The panel, the background and the map layer of one plugin share one engine.
So a `pragma Singleton` declared in a `qmldir` in your folder is one object for all of them while the engine lives (`Shared` in example 1).
A panel-only plugin's singleton dies with the panel.

From `qmldir`:

```
singleton Shared 1.0 Shared.qml
```

From `Shared.qml`:

```qml
pragma Singleton
import QtQml

// One object per plugin engine: the background writes it, the panel reads it.
QtObject {
    property int vfrHudCount: 0
    property int sysStatusCount: 0
    property int savedTotal: 0
    property string savedAt: ""
}
```

## Your panel's window

Your panel is shown in a native window of its own over the centre area.

- `Window.window` is that window, and `parent` chains end at its root.
- Your popups stay inside it.
- Showing a window of your own stops your plugin (`limits.md`).
- While an app dropdown, dialog or toast overlaps the panel, the panel shows a still picture of itself. Your code keeps running, and the live panel returns when the overlap ends.
- Your panel gets keyboard focus only when the user clicks inside it.
- While an app dropdown, dialog or toast covers the panel, the keyboard focus goes to the app. It does not come back by itself when the live panel returns: the user clicks the panel again to type.

## Reload, off switch, `--no-plugins`, stopped plugins

"Reload (다시 읽기)": every plugin stops (panels, parts, engines), own settings and problems are written, the folder is read again, and fresh engines start, so changed files take effect.
Stopped plugins run again. Switched-off ones stay off.

Off switch, in App Settings (앱 설정) → "Plugins (플러그인)": "Turn off (끄기)" stops the plugin at once, and it is not loaded until it is switched on. "Turn on (켜기)" loads it at once.

`--no-plugins`, and a second app started on the same data folder: no plugin code runs.

A plugin stopped by the app (not responding, a window, WorkerScript) stays stopped until "Reload (다시 읽기)", a restart, or off and on again.
Its panel shows the error card "Could not open (열기 실패)".

From API 1.1: whenever a plugin stops, for any reason, its results still on the way are dropped.
The app sets every autopilot stream interval it changed back to the default, except a stream that another running plugin also changed: the last of them to stop sets it back (`limits.md`, Sending limits).

## Vehicles coming and going

- `Addon.vehicles` changes when vehicles connect or disconnect.
- `Addon.activeVehicle` may become `null` at any time.
- An `AddonVehicle` object is deleted when its vehicle goes. Bind through `Addon`; do not keep your own copies.
- Subscriptions with `sysid: 0` follow the active vehicle.

## Theme and language

Theme and language changes reach your engine at once: the `Theme` tokens and `Addon.language` change.
