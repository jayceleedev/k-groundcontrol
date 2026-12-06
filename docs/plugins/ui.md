Plugin API 1.1

# Screens: Qt modules, `Kgc.Ui` and the theme

## Promised Qt modules

You may import these six Qt modules: `QtQuick`, `QtQuick.Controls`, `QtQuick.Layouts`, `QtQuick.Shapes`, `QtQuick.Effects` and `QtQml`.
The app's deployment checks that all six are in its packages and fails when one is missing.

Also allowed, but not promised: `QtQuick.Controls.Basic`, `QtQuick.Controls.Basic.impl`, `QtQuick.Controls.impl`, `QtQuick.Templates` and `QtQml.Models`.
They are what the promised modules and components load.

Every other Qt module is refused.
That includes `QtGraphs`, `QtLocation`, `QtPositioning`, `QtQuick.Dialogs`, `QtQuick3D`, the other Controls styles, `QtQuick.LocalStorage`, `Qt.labs.folderlistmodel`, `Qt.labs.settings`, `QtCore`, `QtQml.WorkerScript` and any module a later app version ships.
Every `Kgc.*` module other than `Kgc.Ui` and `Kgc.Addon` is refused too.
Map and position modules can open connections outside HTTPS.
To draw on the map, use a map layer with `MapShapes` (API 1.1; `api.md` and `lifetime.md`).

Controls draw in the app's Basic style. The app sets it for the whole process.

## Promised `Kgc.Ui` components

The table lists each component's base type and its own public members.
You can also use the members of the base type: an `ActionButton` is a `Button`, a `Toggle` is a `Switch`, and so on.

| Component | Base | Own members |
|---|---|---|
| `ActionButton` | Button | `kind` ("primary" default, "secondary", "ghost", "danger"), `trailingIcon`, `textColor`, `radius`, `outlineColor`, `outlineWidth` |
| `IconButton` | ActionButton | `name` (icon), `hint` |
| `IconGlyph` | Item | `name`, `color`, `source` (url; set it to your own SVG) |
| `Card` | Control | `title`, `content` (default: children) |
| `Chip` | Control | `text`, `level` ("ok", "warn", "danger", "info", "idle"), `radius`, `textColor` (read-only) |
| `Badge` | Rectangle | `value` |
| `StatusDot` | Rectangle | `level`, `softColor` (read-only) |
| `KeyValueRow` | Item | `label`, `value` |
| `ValueTile` | Control | `value`, `unit`, `label` |
| `LevelBar` | Item | `value`, `minimum` (-100), `maximum` (100) |
| `ProgressLine` | ProgressBar | – |
| `Toggle` | Switch | – |
| `CheckRow` | CheckBox | – |
| `RadioRow` | RadioButton | – |
| `ComboField` | ComboBox | `label` |
| `NumberBox` | FocusScope | `value`, `from`, `to`, `stepSize`, `decimals`, `unit`, `acceptableInput` (read-only), signal `valueModified(real value)`, `commit(real next)` |
| `SliderField` | Slider | `unit` |
| `TextBox` | TextField | `label`, `errorText` |
| `PillGroup` | FocusScope | `model`, `currentIndex`, `highlightedIndex`, `spacing`, `delegate`, signal `activated(int index)`, `select(int index)` |
| `HoldToConfirm` | ActionButton | `holdMs` (the app's hold time, read-only for plugins), `progress`, signal `confirmed()` |
| `EmptyState` | Item | `title`, `detail` |
| `BusySpinner` | Item | `running` |
| `Toast` | Label | – |
| `Sparkline` | Item | `values`, `color`, `low`, `high` (read-only) |

Everything else in `Kgc.Ui` may change without notice.

- The chart parts `LineChart`, `BarChart` and `PieChart` use `QtGraphs`, so they do not load in a plugin. You get `Type LineChart unavailable` and the refused module as a problem.
  Draw charts with `Sparkline`, `QtQuick.Shapes` or `Canvas`.
- `GlassSurface` does not work in plugins: your panel window is opaque and has no map under it.
  `Card` keeps its glass look in the aero themes but shows no blur.
- `HoldToConfirm` reads the app's hold time, read-only.

From `Panel.qml`:

```qml
    EmptyState {
        objectName: "glanceEmpty"
        anchors.centerIn: parent
        width: Math.min(parent.width - Theme.inset * 4, Theme.controlHeight * 10)
        visible: !root.vehicle
        title: "No active vehicle"
        detail: "Connect a vehicle to see its mode, altitude and battery"
    }
```

From `Panel.qml`:

```qml
        Card {
            Layout.fillWidth: true
            title: "VFR_HUD"
            KeyValueRow { objectName: "glanceAirspeed"; width: parent.width; label: "Airspeed (m/s)"; value: root.number(hud.fields.airspeed, 1) }
            KeyValueRow { objectName: "glanceGroundspeed"; width: parent.width; label: "Groundspeed (m/s)"; value: root.number(hud.fields.groundspeed, 1) }
            KeyValueRow { objectName: "glanceThrottle"; width: parent.width; label: "Throttle (%)"; value: hud.fields.throttle === undefined ? "–" : String(hud.fields.throttle) }
            KeyValueRow { objectName: "glancePanelCount"; width: parent.width; label: "Shown since the panel opened"; value: String(hud.count) }
        }
```

## Theme tokens

Import `Kgc.Ui` and read `Theme.<name>`. The tokens follow the user's theme and scale at once.

- Colours: `window region surface surfaceAlt ink inkMuted inkInverse inkDisabled line lineStrong accent accentInk ok warn danger info okSoft warnSoft dangerSoft infoSoft addon addonSoft addonLine addonInk`
- Sizes: `uiScale inset controlHeight fontSize titleSize iconSize lineWidth radiusSmall radiusMedium`
- Other: `dark glass fontFamily monoFamily`

`Theme.uiScale` is the app's scale.
Writing it changes only your own plugin, and the app overwrites it when the app's scale changes.
Use tokens, not literal colours, so the four themes work.

From `Panel.qml`:

```qml
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.inset * 2
        spacing: Theme.inset * 2
        visible: root.vehicle !== null
```

## Fonts, palette and size

Your panel root fills the panel body, below the app's header row with your icon, name, version and author. Do not set its size.

Controls inherit the app's font and palette. A plain `Text` does not: set `font.family: Theme.fontFamily` and `font.pixelSize: Theme.fontSize`, as example 1 does.

A plugin cannot add fonts. A font loaded with `FontLoader` is removed again at once, so use `Theme.fontFamily` and `Theme.monoFamily` (`limits.md`, Fonts).

From `Panel.qml`:

```qml
        Text {
            objectName: "glanceIdentity"
            Layout.fillWidth: true
            text: Addon.id + " " + Addon.version + " · API " + Addon.apiVersion + " · app API " + Addon.appApiVersion + " · " + Addon.language
            color: Theme.inkMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
            elide: Text.ElideRight
        }
```

## Icons

To draw your own icon, set `IconGlyph.source` to your SVG, for example `IconGlyph { source: Qt.resolvedUrl("icons/gauge.svg") }`.
Use a single-colour black SVG of 24 × 24.
`IconGlyph.name` draws the app's own icons, whose names are not promised.

The plugin icon of example 1 is such an SVG:

From `icon.svg`:

```xml
<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#000000" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
  <circle cx="12" cy="13" r="8"/>
  <path d="M12 13l4-4"/>
  <path d="M8 18h8"/>
</svg>
```

## Language

`Addon.language` and its signal `languageChanged` tell you the app's language.
`name` and `description` in `plugin.json` can be objects with one text per language (`manifest.md`).

Plugin translation files (`.qm`) are not loaded in 0.8.x. Choose your texts by `Addon.language`.
The `qsTr` texts inside `Kgc.Ui` components follow the app's language.
