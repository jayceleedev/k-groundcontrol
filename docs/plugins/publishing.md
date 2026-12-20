Plugin API 1.1

# Publishing a plugin on GitHub

From app 0.8.2 a user can install your plugin from its GitHub repository: App Settings (앱 설정) → "Plugins (플러그인)" → "GitHub address (GitHub 주소)" → "Install (설치)".
This page says what your repository needs and what the app does with it.

## Repository layout

- Put `plugin.json` at the repository root, with the files it names.
- Everything in the repository becomes the plugin folder. A README, a LICENSE and the like are fine.
- The install is refused when the repository holds any of these:
  - `.so`, `.dll` or `.dylib` files;
  - precompiled `.qmlc`, `.jsc` or `.mjsc` files (the app never runs precompiled code);
  - a `qmldir` with a `plugin` line, or one longer than 64 KiB;
  - symbolic links, anywhere.
- A `qmldir` whose `module` line names a `Qt…` or `Kgc…` module is installed but does not load (`limits.md`, Imports).

## Releases and the default branch

- The app takes your latest full release. Pre-releases and drafts are skipped.
  When the repository has no release, the app takes its default branch.
- A pasted `/tree/<branch>` or `/releases/tag/<tag>` address is reduced to the repository.
  The install window then says "Branch or tag in the address is not used (주소의 가지/태그 사용 안 됨)".
- Release assets are not used: the app downloads GitHub's source zip.
- Accepted address forms: `https://github.com/<owner>/<repo>` (also with `.git`, `www.` or `http://`), `git@github.com:<owner>/<repo>.git`, and `<owner>/<repo>`.

## What the app checks

- The download is at most 32 MiB.
- The zip has at most 2000 entries.
- Each file is at most 16 MiB, and all files together at most 64 MiB.
- The zip has one top folder (GitHub's `<owner>-<repo>-<sha7>/`, which is removed) or `plugin.json` at its root.
- Below the top folder:
  - each name is valid UTF-8 (a name cut in the middle of a character is refused);
  - names are at most 200 characters, and each part of a name at most 100 characters and at most 255 bytes in UTF-8;
  - no `\`, `:`, `<>"|?*` or control characters;
  - no Windows device names, also with spaces before the extension (such as `nul .txt`);
  - no name part that ends with a dot or a space;
  - no two names that differ only in case.
- No encrypted entries; only stored or deflated ones. Each file's CRC is checked, and a file shorter or longer than the size the zip declares is refused (`size differs from the zip: <file>`).
- `plugin.json` is valid and its `id` is free.
  A plugin with the same id that was put into the folder by hand or installed from another repository blocks the install: "A plugin with this id is already in the folder: <id> (같은 id의 플러그인이 폴더에 이미 있음: <id>)".
  One installed from the same repository is updated instead.
- Then the install window shows the name, the author, the source and "Needs API x.y · this app a.b (필요한 API x.y · 이 앱 a.b)". It installs only when the plugin is compatible.

The folder becomes `plugins/<id>/`, whatever the repository is called.
A newly installed plugin goes to the end of the plugin list, switched on.
The commit is read from the zip comment.

While the app gets the release information, downloads and checks the files, the user can press "Cancel (취소)".
Closing App Settings in that time, or while the install window is open, cancels too. Nothing in the plugin folder changes.
From "Installing (설치 중)" the install runs to its end.

## Updates and rolling back

- The user presses "Check for update (업데이트 확인)". There are no automatic updates.
- The app compares your latest release tag (or the head of the branch) with what it installed, and reads the new `plugin.json` for its `version` and `apiVersion`.
- Raise `version` for every release. Keep `id`.
- One previous version is kept for "Roll back to previous version (이전 버전으로 되돌리기)". Rolling back needs that version to be compatible.
- Own settings survive update and rollback.

## What the app records

The app records the source address, the release tag or branch, the commit and the install time, and shows them under "Source (출처)".
Plugins put into the folder by hand show "Put into the folder directly (폴더에 직접 넣음)" and have no update check.

## Example repository

[`jayceleedev/kgc-plugin-test`](https://github.com/jayceleedev/kgc-plugin-test) is a minimal plugin published this way, with the full releases v1.2.0 and v2.1.0.
Its `README.md` shows how to make and publish your own plugin from it.
Its `AGENTS.md` is written for AI coding agents that make or change a plugin.

## Registering

Open a "Plugin registration" issue to tell the K-GroundControl author about your plugin.
`licence.md` says when you need it and gives the link to the form.
