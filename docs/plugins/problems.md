Plugin API 1.1

# Problems

## Where problems show

- The left plugin entry shows a red chip "Error (오류)" when there are problems since the last load.
- In App Settings (앱 설정) → "Plugins (플러그인)", the plugin's row chip shows "Errors n (오류 n)".
- "Details (자세히)" lists each problem with its time, file:line and text; a repeated problem ends with its count `×n`.
- "Copy problems (문제 복사)" puts a report on the clipboard, in this form:
  - `Plugin: <id> <version> (API <apiVersion>)`
  - `App: K-GroundControl <app version> (plugin API <x.y>)`
  - `Source: folder` for a plugin put into the folder by hand; from app 0.8.2, for a plugin installed from GitHub, `Source: <address without https://> · release <tag> · commit <first 7 characters> · installed <yyyy-MM-dd HH:mm, local time>` (`branch <name>` instead of `release <tag>` when it came from the default branch), for example `Source: github.com/example-labs/kgc-gimbal · release v1.2.0 · commit 3f2a9c1 · installed 2026-12-03 14:02`
  - `Problems:`
  - for each problem: `yyyy-MM-dd HH:mm:ss  v<version>  <file:line>  <text>`, where `<version>` is your plugin's version when it happened; `  (×n)` is added at the end when it happened more than once
- "Clear problems (문제 지우기)" deletes them.

Problems are kept across restarts.
Problems from an older load or from another version of your plugin are greyed, with their version.

## What becomes a problem

- Load errors of your files: Qt's text, with file:line.
- Runtime errors and warnings of your engine, also those from `Kgc.Ui` files you use.
- `console.warn` and `console.error` from your files.
- Refused imports, files and requests, refused icons, windows and WorkerScript, a stop for not responding, throwing callbacks, settings limits and dropped messages.
- From API 1.1: refused sends (commands, mode changes, raw messages and parameter writes), dropped notifications and map shapes that were skipped.

A problem's text is cut to 2000 characters and its file to 500 (`limits.md`).

## Problem texts

The texts are English and are never translated. `%1` and `%2` stand for the details.

- `Not responding: stopped after %1 ms`
- `Not responding (not interruptible): stopped after %1 ms`
- `Request refused: %1`
- `File outside the plugin folder refused: %1`
- `Module not available to plugins: %1`
- `Native qmldir refused: %1`
- `Root must be an Item: %1`
- `Root must be a MapShapes: %1`
- `Icon refused: %1`
- `Windows are not available to plugins: stopped`
- `WorkerScript is not available to plugins: stopped`
- `Opening files is not available to plugins: %1`
- `Unknown message: %1`
- `Messages dropped: %1 in the last 10 s (%2)`
- `Subscription limit reached: %1`
- `Callback error: %1`
- `Settings limit reached: %1`
- `Problems suppressed: %1 in 10 s`

From API 1.1 (`api.md`, Sending and Results; `limits.md`, Sending limits):

- `Command refused: %1 (%2)`
- `Message refused: %1 (%2)`
- `Parameter write refused: %1 (%2)`
- `Notification dropped: more than one per 2 s`
- `Map shape %1: %2`

In `Root must be an Item: %1` and `Root must be a MapShapes: %1`, `%1` is the relative path of the part, for example `Panel.qml` or `Layer.qml`.

## Debugging

- Start the app with `--log-level debug` to see your `console.log` lines (`Plugin console: <id>, <text>`) in the app log, `<data folder>/logs/app/`.
- Each new problem also goes to the app log as a WARN line `Plugin problem: <id>, <file>:<line>, <text>` in the category `kgc.addon`.
  The suppression summary is the exception: its WARN line is `Plugin problems suppressed: <id>, <n> in 10 s`.
  A repeat that only raises a line's count (`×n`) is not logged again.
- The app log window shows the same lines, as plain text.
- Press "Reload (다시 읽기)" after every change.
- Test without a vehicle (`Addon.activeVehicle` is `null`) and with one.
- A refused module adds Qt's own line `module identifier directive requires one argument, but 0 were provided`.
  It points at the import line or, when the refused `qmldir` is the one of the file's own folder, at line 1 of the module file that the app hands Qt instead.
- A refused file adds Qt's line about the replaced address `qrc:/kgc-blocked/<n>` (`No such file or directory`, `Cannot open: …`).
