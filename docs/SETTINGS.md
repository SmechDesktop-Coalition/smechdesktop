<!--
SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
SPDX-License-Identifier: GPL-3.0-or-later
-->

# SmechDesktop Settings (design)

Status: **built** (settings/ in this repository, package smechdesktop-settings). This replaced porting Winbar's own settings menu
(2026-12-11): that menu configures Winbar's X11 bar, which SmechBar does not use. The app has nine pages: Taskbar, Appearance,
Windows, Fonts, Input, Applications, Session, Display and System. The table below was the first plan; the pages added since are
keyboard layouts (kxkbrc), cursor (kcminputrc), fonts, icon theme and formats (kdeglobals), default applications
(mimeapps.list), startup entries (an override file with Hidden=true), the idle lock (the startup entry that carries its
timeout), and the notification time and position (mako, started from a copy of the packaged config). Values are checked
against what is installed (layouts, themes, applications), and nothing outside the list of settings can be written.

## What it is

A small Qt 6 and Kirigami (QML) application, `smechdesktop-settings`, in `settings/` of this repository, shipped as
its own binary package (`Architecture: any`; the other packages are `all`). It edits the settings of SmechBar and of the
SmechDesktop session. It does not replace KDE's System Settings, and it does not edit anything the packages ship.

## What it edits (the real settings today)

| Page | Setting | File | How a change takes effect |
|---|---|---|---|
| Taskbar | pinned apps (list), labels on task buttons, calendar week starts on Sunday, network command | `~/.config/smechbar/smechbar.conf` (keys `pinned`, `labels`, `week_starts_sunday`, `network_command`) | SmechBar reads this file at start. **Needs a small change in SmechBar** (reload on `SIGHUP`) so a change applies at once; until then the page offers "Restart the bar". |
| Appearance | background, surface, accent and text colors, wallpaper | `~/.config/smechdesktop-branding.conf` (keys `BackgroundColor`, `SurfaceColor`, `AccentColor`, `TextColor`, `Wallpaper`; read by `smechdesktop-brand`, user directory first) | The wallpaper helper and the bar read it at start; same restart or reload step. |
| Windows | button order, border size, focus policy, number of virtual desktops, blur | `~/.config/kwinrc` (keys shipped in `config/xdg/kwinrc`) | `org.kde.KWin /KWin reconfigure` over D-Bus. |
| Display | monitors: on/off, resolution, refresh rate, scale, rotation, position, main monitor | not a file: read and written through `kscreen-doctor` (package `libkscreen-bin`, a Recommends), so KWin keeps the one display configuration | immediately; the page asks "keep these settings?" and reverts by itself after 15 seconds. |
| Lock | idle time before the screen locks | `~/.config/autostart/smechdesktop-idle.desktop`, which overrides the shipped entry of the same name (the autostart runner lets the earlier directory win) | next login, or restart `swayidle`. |
| Notifications | display time, screen corner | `~/.config/mako/config` | `makoctl reload`. |

Keyboard shortcuts are not in the first version: KWin and `kglobalacceld` own them, and changing them correctly goes
through KGlobalAccel, not through the file. There is no search page; SmechDesktop has no search to configure.

## Rules the app follows

- **User files only.** It writes under `~/.config`. It never edits `/etc`, `/usr` or the files the packages install.
- **Keep what it does not understand.** Unknown keys, comments and ordering in a file are preserved; only the keys the
  page owns change.
- **Atomic writes.** Write a temporary file in the same directory and rename it over the target, so a crash cannot leave
  half a file.
- **Validate before saving.** Colors are `#rrggbb`, numbers are in range, paths exist for the wallpaper.
- **Show what changed.** Each page can reset to the packaged default by removing its keys from the user file.
- **Nothing is applied silently.** If a setting needs a restart, the page says so.

## Build and packaging

- Build-Depends additions: Qt 6 base and declarative development packages, KDE Frameworks 6 Kirigami and extra
  CMake modules (exact package names verified when the first version is built); runtime `qml6-module-org-kde-kirigami`,
  which KWin already pulls in.
- New binary package `smechdesktop-settings`, recommended by `smechdesktop-generic`; the branded package adds nothing
  to it. `debian/copyright` gets a stanza for the new directory, and `lrc`, `licensecheck`, `cme` and `lintian` are run
  as for every other package (see the packaging rules).
- Tests: QtTest unit tests for the file reader and writer (round trip, unknown keys kept, atomic write), and a
  headless load of the QML with `QT_QPA_PLATFORM=offscreen`; plus a check in `tests/verify-packages.sh`.

## Open questions

- SmechBar's reload on `SIGHUP` (a change in the SmechBar repository) versus a restart button.
- Whether the Appearance page is shown by the generic package (neutral colors only) or only by the branded one.
- Whether the first version also includes the keyboard layout, which KWin reads from `kxkbrc`.
