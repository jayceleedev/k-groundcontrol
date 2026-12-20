Plugin API 1.1

# Licence

K-GroundControl is licensed under the GPL-3.0 (`LICENSE`) with a plugin exception (`PLUGIN-EXCEPTION.md`).
Both files are at the root of the K-GroundControl repository.

## Which licence your plugin can use

| Your plugin's licence | What you do |
|---|---|
| Compatible with the GPL-3.0, such as GPL-3.0, LGPL-3.0, MIT, BSD or Apache-2.0 | Nothing more. Registering is welcome: it tells the K-GroundControl author about your plugin. |
| Any other licence, such as closed source or commercial | Register the plugin before you first give it to anyone. The plugin exception then lets you choose any licence. |

These rules are about giving your plugin to other people.
A plugin that you only use yourself needs nothing.

The exception covers plugins as these documents describe them: a plugin folder that uses the app only through `Kgc.Addon`, `Kgc.Ui` and the Qt modules the app lets plugins import (`ui.md`, Promised Qt modules).
The app refuses anything else (`limits.md`, Imports).

## Registering

Open an issue with the "Plugin registration" form:
https://github.com/jayceleedev/k-groundcontrol/issues/new?template=plugin-registration.yml

The form asks for:

- the plugin `id`, name and author;
- its licence;
- its GitHub repository, or another way to reach you when the plugin has no public repository;
- whether it may be listed in the plugin search.

Opening the issue is the registration.
The K-GroundControl author keeps a list of registered plugins for the plugin search of app 0.8.3 (`publishing.md`, The plugin list), and decides which plugins go into it.
That choice does not affect the exception.
Only a plugin in a public GitHub repository with a full release can be listed, because the app installs plugins from GitHub releases (`publishing.md`).

## Code you copy

- `examples/plugins/` in the K-GroundControl repository is part of K-GroundControl and stays under the GPL-3.0.
  Code copied from there keeps that licence, also in a registered plugin.
- [`jayceleedev/kgc-plugin-test`](https://github.com/jayceleedev/kgc-plugin-test) is under the MIT licence.
  Start from it when you want to choose your plugin's licence freely.
