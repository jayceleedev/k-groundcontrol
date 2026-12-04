Plugin API 1.0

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
2. then the plugins the app called most recently (creating a part, delivering a message or a vehicle change).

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
- Icon SVG ≤ 64 KiB and drawn within 200 ms (`manifest.md`).
- Own settings: ≤ 256 keys, ≤ 64 KiB, arrays and objects nested ≤ 32 levels.
- ≤ 64 subscriptions.
- Latest-value delivery: ≤ 20 per second per (message, sysid, compid).
- `every`: ≤ 50 messages per second per plugin. Drops are reported as `Messages dropped: <n> in the last 10 s (<names>)`.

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
