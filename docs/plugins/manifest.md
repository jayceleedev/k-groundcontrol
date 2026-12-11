Plugin API 1.1

# plugin.json

Every plugin folder holds a `plugin.json` at its top.
It is a UTF-8 JSON object.

## plugin.json fields

| Field | Rule | Required | Since |
|---|---|---|---|
| `id` | `^[a-z0-9][a-z0-9-]{2,39}$`, not a Windows device name (`con` `prn` `aux` `nul` `com0`–`com9` `lpt0`–`lpt9`); must equal the folder name | yes | 1.0 |
| `name` | string of 1–60 characters (code points) with at least one that is not a space, no control or format characters and no line or paragraph separators (such as a line break, U+202E, U+200B, U+2028; an emoji joined with U+200D counts too) and none of the letters that draw nothing (U+115F, U+1160, U+3164, U+FFA0, U+2800), or an object language → such a string (`{"en": "…", "ko": "…"}`) | yes | 1.0 |
| `version` | `"x.y.z"`: exactly three parts, no leading zeros, each ≤ 99999 | yes | 1.0 |
| `apiVersion` | JSON **string** `"major.minor"`, each part `0` or `1`–`9999` without leading zeros | yes | 1.0 |
| `author` | string of 1–100 characters, same character rule as `name` | yes | 1.0 |
| `description` | like `name`, up to 500 characters | no | 1.0 |
| `icon` | relative path ending in `.svg` (lower case) of a file in the folder; default: the app's puzzle icon | no | 1.0 |
| `panel` | relative path of a `.qml` file; root must be an `Item` | at least one of the three | 1.0 |
| `background` | relative path of a `.qml` file; root any `QtObject` (never shown) | 〃 | 1.0 |
| `mapLayer` | relative path of a `.qml` file; root must be `MapShapes` | 〃 | 1.1 |

## Paths

Paths use `/` only. A path has no leading `/`, no `\`, no `:`, and no empty, `.` or `..` segment. It has at most 200 characters.

Unknown fields are ignored.
A `plugin.json` larger than 64 KiB is refused.

## Name and description languages

`name` and `description` may be a string or an object that maps a language to a string (`{"en": "…", "ko": "…"}`).
The app picks the entry for its current language (`"ko"` or `"en"`), then `"en"`, then the entry whose language code comes first in alphabetical order.
A JSON object keeps no order, so the order in your file does not count.

The app shows `name`, `description` and `author` as plain text, never as rich text.
Where a long one does not fit, such as the panel header or a settings row, its end is cut with `…`. Keep them short.

## Icon

The app never draws your SVG on its screen thread.
When it reads the folder, it draws the SVG once, on a worker thread, into a 48 × 48 picture kept in memory.
It shows only that picture: in the left list, in the panel header and in the settings row.

An SVG larger than 64 KiB, one that Qt cannot read, or one that takes longer than 200 ms to draw is replaced by the puzzle icon.
It also gives the problem `Icon refused: <file>`.
After you change the icon file, "Reload (다시 읽기)" draws it again.

Keep the icon small and simple, and give it a square view box.
The picture is tinted in the app's colours.
Only single-colour **black on transparent** artwork comes out in the theme colour; coloured or white pixels come out brighter.

## Versions

`version` is your plugin's own version.
The app compares it part by part, as integers, when it looks for updates (app 0.8.2).

## apiVersion and compatibility

A plugin is compatible when its `apiVersion` has the same major as the app's plugin API and its minor is not above the app's minor.
Each part is compared as an integer, so `"1.10"` is newer than `"1.9"`.

| App's plugin API | Loads | Refuses |
|---|---|---|
| 1.1 | `"1.0"` ✓, `"1.1"` ✓ | `"1.2"` ("API 1.2 needed (API 1.2 필요)"), `"2.0"`, `"0.9"`, `"1.10"` |
| 1.10 | `"1.9"` ✓ | |

App 0.8.0 has plugin API 1.0; apps 0.8.1 and 0.8.2 have plugin API 1.1 (`README.md`, Versions).

Declare the **lowest** API that has every member you use. The "Since" column of `api.md` tells you which.
The check runs again at every start and at every "Reload (다시 읽기)", so an app update can make a refused plugin load.

## Why a plugin is not loaded

The app checks in this order and shows only the first reason it finds.

| Order | Reason (list and settings chip) | Korean on screen | Details (자세히) → "Reason (이유)" (English) |
|---|---|---|---|
| 1 | Contains a link | 링크 포함 | path of the first link, e.g. `Other.qml` (the folder name when the folder itself is a link) |
| 2 | Native code | 네이티브 코드 | path of the first `.so`/`.dll`/`.dylib`, precompiled `.qmlc`/`.jsc`/`.mjsc` (refused early so you see it; the app never runs precompiled code, `limits.md` Files) or a `qmldir` with a `plugin` line or longer than 64 KiB, e.g. `lib/qmldir` |
| 3 | plugin.json error | plugin.json 오류 | `plugin.json missing`, `not JSON at line 4`, `name: missing`, `version: bad value` |
| 4 | Folder name is not the id | 폴더 이름과 id 다름 | `id is broken-folder-2` |
| 5 | File missing | 파일 없음 | the declared path, e.g. `Panel.qml` |
| 6 | API x.y needed | API x.y 필요 | (the "Compatibility (호환성)" line: "Needs API 2.0 · this app 1.0 → not compatible (필요한 API 2.0 · 이 앱 1.0 → 호환 안 됨)") |
| – | Off | 꺼짐 | – (the user switched it off) |

Other "Reason (이유)" texts for a plugin.json error are `<field>: bad path`, `not a JSON object`, `larger than 64 KiB` and `no panel, background, mapLayer, window or cell` (app 0.8.2 and later; earlier apps say `no panel, background or mapLayer`).
In `not JSON at line N`, N is the line where the JSON error is.
For a link or native code, the reason names the first such file by relative path in name order.

## Example

The `plugin.json` of `examples/plugins/vehicle-glance/`:

```json
{
  "id": "vehicle-glance",
  "name": {"en": "Vehicle glance", "ko": "기체 한눈에"},
  "version": "1.0.0",
  "apiVersion": "1.0",
  "author": "K-GroundControl",
  "description": "Mode, altitude, battery and VFR_HUD of the active vehicle",
  "icon": "icon.svg",
  "panel": "Panel.qml",
  "background": "Background.qml"
}
```
