Plugin API 1.1

# K-GroundControl plugins

## What a plugin is

A plugin is one folder that you put into `plugins/<id>/` in the app's data folder.
It holds a `plugin.json` and QML files, and it may also hold JavaScript, SVG and image files.
You add and remove a plugin without rebuilding the app.

Each plugin runs in a QML engine of its own.
It talks to the app only through `Kgc.Addon`, and it draws in the app's look with `Kgc.Ui`.

The app does not accept native code (C++ or shared libraries).
It does not read precompiled QML or JavaScript either: a folder that contains `.qmlc`, `.jsc` or `.mjsc` files is only listed, never loaded (`limits.md`, Files).

A plugin runs inside the app's process with the rights of the user.
The app treats it as trusted code, like a program the user installs.
The boundaries keep an honest plugin from upsetting the app by mistake.
They do not contain a plugin that was written to do harm (`limits.md`, "What the limits do" and "Known gaps").

## Where plugins live

The data folder is, by default:

- Linux: `~/.local/share/K-GroundControl`
- Windows: `%LOCALAPPDATA%\K-GroundControl`

The command line option `--data-dir <path>` or `kgc.ini` changes it.

Plugins live in `plugins/` inside the data folder.
The easiest way there is App Settings (앱 설정) → "Plugins (플러그인)" → "Open plugin folder (플러그인 폴더 열기)", or the folder button in the header row of the left plugin page.
From app 0.8.3 a user can also search the registered plugins under "Find (찾기)" in "Plugins (플러그인)" and install them from GitHub (`publishing.md`, The plugin list).

- The folder name must be exactly the `id` in its `plugin.json`, letter for letter.
- Folders whose name starts with `.` are not read.
- What the app records about plugins (order, problems, own settings, and from app 0.8.2 the source and the previous version) is in the sibling folder `plugin-records/`.
  It belongs to the app. Do not touch it.
- Keep `plugins/` and `plugin-records/` on the same drive.
  If you turn `plugins` into a link to another drive, the app (0.8.2) refuses to install, update, roll back or remove a plugin before it starts, because it replaces folders by renaming them.

## Quick start

1. Copy the folder `examples/plugins/vehicle-glance/` into `plugins/`.
2. In the switch at the very top of the left menu, choose "Plugins (플러그인)".
3. Press "Reload (다시 읽기)" in the header row.
4. Press the entry "Vehicle glance" ("기체 한눈에" when the app language is Korean). Its panel opens in the centre.

In App Settings (앱 설정) → "Plugins (플러그인)" you see the order (▲▼), the state and "Details (자세히)".

## The development loop

Edit your QML files, then press "Reload (다시 읽기)".
Every plugin engine is created anew with your changed files. You do not restart the app.
An open plugin panel closes: press your entry again to see the change.

Problems are in App Settings (앱 설정) → "Plugins (플러그인)" → "Details (자세히)". See `problems.md`.

## Start without plugins

Start the app with `--no-plugins` on the command line, and no plugin code runs. The plugins are only listed.
Use it when a broken plugin makes the app misbehave.

If you start a second app on the same data folder, the second app also opens without plugins.
Only one app loads plugins and writes their records. Close the first app, then start again.
The second app's plugin page says so with a text of its own, different from the `--no-plugins` text: another K-GroundControl uses the folder.

## Versions

| App | Plugin API |
|---|---|
| 0.8.0 | "1.0" |
| 0.8.1 | "1.1" |
| 0.8.2 | "1.1" (no API change; installing from GitHub is added) |

## Map of the documents

| File | What it covers |
|---|---|
| `README.md` | This page: what a plugin is, where it lives, the first steps |
| `manifest.md` | `plugin.json`: fields, paths, icon, versions, why a plugin is not loaded |
| `api.md` | `Kgc.Addon`: `Addon`, `AddonVehicle`, state fields, `MessageSubscription`, and from API 1.1 sending, results, notifications and `MapShapes` |
| `ui.md` | Promised Qt modules, `Kgc.Ui` components, theme tokens, fonts, icons, language |
| `lifetime.md` | When engines, panels, backgrounds and map layers are created and destroyed |
| `limits.md` | What the app refuses, the limits (from API 1.1 also the sending limits), and the known gaps |
| `problems.md` | Where problems show, the problem texts, debugging |
| `publishing.md` | From app 0.8.2: how to publish a plugin on GitHub so that users can install, update and roll it back from the app |
| `licence.md` | Which licence your plugin can use, and how to register it |

The example plugins:

- `examples/plugins/vehicle-glance/` (plugin API 1.0): a panel, a background and a `qmldir` singleton; it reads the vehicle state and a message.
- `examples/plugins/sitl-tools/` (plugin API 1.1): a panel whose buttons send modes, commands, a parameter write, a raw message and a notification, and a map layer that draws a circle around home. It is made for ArduCopter SITL.
- [`jayceleedev/kgc-plugin-test`](https://github.com/jayceleedev/kgc-plugin-test) (plugin API 1.0): a minimal panel plugin that you install from GitHub (app 0.8.2), with a `README.md` on making and publishing your own and an `AGENTS.md` for AI coding agents (`publishing.md`, Example repository).
