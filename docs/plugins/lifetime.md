Plugin API 1.0

# Lifetime: engines, panels and backgrounds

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

## Sharing state

The panel and the background of one plugin share one engine.
So a `pragma Singleton` declared in a `qmldir` in your folder is one object for both of them while the engine lives (`Shared` in example 1).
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

## Vehicles coming and going

- `Addon.vehicles` changes when vehicles connect or disconnect.
- `Addon.activeVehicle` may become `null` at any time.
- An `AddonVehicle` object is deleted when its vehicle goes. Bind through `Addon`; do not keep your own copies.
- Subscriptions with `sysid: 0` follow the active vehicle.

## Theme and language

Theme and language changes reach your engine at once: the `Theme` tokens and `Addon.language` change.
