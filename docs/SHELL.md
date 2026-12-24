<!--
SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
SPDX-License-Identifier: GPL-3.0-or-later
-->

# SmechDesktop shell: desktop, files, design system (plan)

Status: **steps 1 to 4 built** (wallpaper engine and menu, desktop icons, `SmechUI`, file manager; 2026-12-24); step 5 is a plan (2026-12-21, requested by Smech). Branch `desktop-shell`.

## Goal

SmechDesktop runs KWin without plasmashell. Today the wallpaper is `swaybg` and there is no desktop, no file manager of
our own and no shared look. This plan adds three things that share one design:

1. **`smechdesktop-desktop`**: our wallpaper engine, desktop icons, folder icons and the desktop right-click menu.
   It replaces `swaybg`.
2. **`smechdesktop-files`**: our file manager.
3. **A shared UI kit** (QML module `SmechUI`): colors, type, shapes, menus and controls, used by the desktop, the file
   manager and the Settings app, so the whole desktop looks like one product.

## Decisions (change them here if you disagree)

- **Qt 6 + QML, not C.** Earlier I assumed C like `smechbar-wl.c`. With icons, drag and drop, rename, thumbnails and
  menus, plain C would mean writing a toolkit. The Settings app is already Qt 6 + Kirigami, so the desktop and the file
  manager use the same stack. The wallpaper surface is a layer-shell client on the background layer through LayerShellQt
  (KWin implements `zwlr_layer_shell_v1`).
- **KIO for files.** Listing, thumbnails, trash, copy/move with progress, mime types, "open with" and places all come from
  KDE Frameworks (KIO, KFileMetaData, Solid), so we do not rewrite them; we only draw our own interface.
- **Design source of truth = the branding config** (`BackgroundColor`, `SurfaceColor`, accent, text, icon theme), read
  through `libexec/smechdesktop-brand`, plus the look the start menu already has: rounded cards, Inter, Material icons,
  orange accent. Components are specified once in `SmechUI` and reused.
- **Folder icons**: see "Icons" below. We will not ship an icon set made by an AI image tool.

## 1. smechdesktop-desktop

- **Wallpaper engine**: one layer-shell surface per output, background layer, per-output scale (integer now, same as
  `winbar-wl`). Modes: fill, fit, center, stretch, tile, plus a solid color. Reads `Wallpaper=` and `BackgroundColor`
  from the branding config; reloads when the file changes or on a D-Bus call. Later: folder slideshow with a timer.
- **Desktop icons**: shows `~/Desktop` (XDG desktop dir), grid layout with a persisted position per file, drag to move,
  rubber-band selection, rename in place (F2), open on double-click, thumbnails for images, drag and drop in and out
  (including from the file manager), sort and auto-arrange, a setting to turn icons off.
- **Folder icons**: folders and the Trash/Home shortcuts render with the SmechDesktop folder icon (below); folders with
  custom icons or emblems keep them.
- **Right-click menu** (the same card style as the start menu): New folder, New file, Paste, Change wallpaper…,
  Sort by, Arrange icons, Open terminal here, Display settings, Settings. On an icon: Open, Open with…, Rename, Copy,
  Cut, Move to Trash, Properties. "Change wallpaper…" opens the file chooser and writes the key; the Settings app edits
  the same key.
- **IPC**: D-Bus `org.smechdesktop.Desktop` (`reload`, `setWallpaper`, `toggleIcons`).
- Packaging: new binary package `smechdesktop-desktop`; `smechdesktop-generic` drops `swaybg` and the autostart entry
  runs the new program.

## 2. smechdesktop-files

Qt 6 + QML on KIO, same window chrome and menu style as Settings.

- Sidebar (Places: Home, Desktop, Documents, Downloads, Pictures, Trash; devices through Solid; bookmarks), tabs, address
  bar with breadcrumbs, back/forward/up, list, grid and compact views, sort and group, hidden-files toggle, filter and
  search, thumbnails, a preview pane, properties, "open with", "open terminal here", drag and drop, undo, a progress
  area for copy/move/delete, Trash with restore, rename (F2) and batch rename later.
- Registered as the default handler of `inode/directory`; `xdg-open` on folders (start menu "Open in folder", the
  desktop) uses it.
- Packaging: `smechdesktop-files`.

## 3. Design system and the UI redesign

- `SmechUI` QML module in one place (`ui/`), imported by the desktop, the file manager and Settings: tokens (colors from
  branding, spacing scale, corner radii, elevation, durations), Inter type scale, buttons, toggles, list rows, cards,
  menus, dialogs, toasts, sidebar, tabs, and focus rings. High contrast and keyboard use are part of each control.
- Restyle the Settings app and the start menu to the same tokens, then check every screen for alignment, contrast,
  scaling at 1x/2x and long-text behavior (screenshots in the nested rig).

## Icons (folder icon and friends)

Our own folder icon must be an original design under CC-BY-SA-4.0 (same as the mascot). Written options, pick one:
(a) you draw it (Inkscape, or Canvix on localhost) and I wire it into the theme and tint it from the accent color;
(b) start from an existing free folder icon (Breeze, LGPL-3.0-or-later, keep its notices) and change shape and color,
recorded in `branding/README.md`; (c) I write a plain geometric SVG by hand. Option (c) is AI-assisted work and, by your
own reasoning, may not be copyrightable, so (a) or (b) is safer for a logo-like asset. Default until you decide: (b).

## Order of work

| # | Part | Done when |
|---|---|---|
| 1 | Wallpaper engine + menu skeleton, `swaybg` removed | wallpaper draws on all outputs at 1x/2x, right-click menu opens and changes the wallpaper; UI test in the nested rig |
| 2 | Desktop icons + folder icons | icons list, move, rename, open, trash; tests |
| 3 | `SmechUI` kit; restyle Settings and start menu | one set of tokens in all three apps; screenshots at 1x/2x |
| 4 | File manager MVP | browse, open, copy/move/trash, places, tabs; default for `inode/directory` |
| 5 | File manager and desktop features | preview pane, search, undo, slideshow, batch rename, and what we find missing |

Every part ships with tests (headless KWin rig), REUSE/`licensecheck` clean files, man pages and Debian packaging checks
(`lintian`, `lrc`, `cme`, `reuse lint`) like the existing packages.

## Multi-monitor and display settings (added 2026-12-21)

- **Display settings page** in `smechdesktop-settings` (new page "Display"): lists every output with its name, make and
  model; per output: enable or disable, resolution and refresh rate (from the modes KWin reports), scale, rotation,
  position relative to the other outputs (left of, right of, above, below, or mirror) and which one is primary; a
  preview of the arrangement and an "Apply" with a 15-second "keep these settings?" confirmation that reverts on its own
  (a wrong mode must never leave the user with a black screen). Backend: `kscreen-doctor` (libkscreen; `--json` to read,
  `output.NAME.*` arguments to write), so KWin stays the single owner of the display configuration; nothing is written
  that KWin does not accept. The packages gain a dependency on `kscreen` (provides `kscreen-doctor`) or `libkscreen2`
  tools, to be checked against the archive.
- **Context menu**: "Display Settings" starts `smechdesktop-settings --page display` (needs a `--page` option on the
  settings app, which also lets the start menu and the tray open other pages).
- **SmechBar on every monitor**: one bar per output. First version: one `smechbar` process per output (the parent
  watches `wl_output` globals, starts a bar for each output and stops it when the output goes away); only the primary
  bar hosts the tray (StatusNotifierWatcher, notifications), the others show the start tile, tasks and the clock. Each
  bar binds its layer surface to its own output and uses that output's scale. Tasks list all windows on every bar at
  first; "show only this monitor's windows" needs per-window output data that `plasma-window-management` does not give,
  so that is a later step.
- **Start menu** opens on the output of the bar whose start tile was used.
- **Wallpaper engine**: one surface per output with its own scale (already in the plan), and a wallpaper per output
  is a later option.
- **Tests**: the nested KWin gets two virtual outputs (`kwin_wayland --output-count 2`, or `--virtual` with
  `--width/--height` twice) and the rig checks that both bars exist, that the tray is only on the primary, and that
  hot-plugging an output adds or removes a bar.

Order: 1. `--page` option and the Display page (works with one monitor too), 2. context menu item (with the wallpaper
engine, part 1 above), 3. SmechBar per output.
