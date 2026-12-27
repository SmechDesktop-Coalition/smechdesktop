# What replaces plasmashell

SmechDesktop runs `kwin_wayland` as the compositor and window manager and does **not** start
`plasmashell`. Everything plasmashell normally supplies has to come from somewhere else.
All names below exist as packages in Debian forky/sid and Ubuntu 26.04 ("resolute")
(checked 2026-12-08).

| Job | Provided by | Package | Notes |
|---|---|---|---|
| Compositor, window manager, decorations, desktop switching | `kwin_wayland` | `kwin-smechdesktop` (6.6.x, private prefix) | Started through `kwin_wayland_wrapper`, as Plasma's own unit does. Falls back to the system `kwin-wayland` when the private build is absent. |
| Global shortcuts | `kglobalacceld` | `kglobalacceld` | D-Bus activated by KWin. Defaults in `config/xdg/kglobalshortcutsrc`. |
| Wallpaper, desktop right-click menu | `smechdesktop-desktop` (Qt Quick on the layer-shell background layer) | `smechdesktop-desktop` | KWin implements `zwlr_layer_shell_v1`. |
| Taskbar, tray | SmechBar (Wayland front end of the Winbar fork) | `smechbar` | Pinned apps, window lists, system tray, network, volume, battery, Bluetooth, notification panel, clock. See `winbar-wayland/PLAN.md`. |
| Start menu | `winbar-wl` (the Wayland port of Winbar's menu) | `smechbar-startmenu` | Meta or the start button: search, all apps, Settings, lock, sign out, restart, shut down. The start button falls back to the launcher when it is not running. |
| Settings | `smechdesktop-settings` | `smechdesktop-settings` | See `docs/SETTINGS.md`. |
| File manager | `smechdesktop-files` | `smechdesktop-files` | See `docs/SHELL.md`. |
| Application launcher | `fuzzel` (or `krunner`/`wofi`) via `smechdesktop-launcher` | `fuzzel` (Recommends) | Bound to Meta+Space. |
| Notifications | `mako` | `mako-notifier` (Recommends) | Any `org.freedesktop.Notifications` server works. |
| Polkit agent | `polkit-kde-agent-1` | `polkit-kde-agent-1` | Its own autostart entry is `OnlyShowIn=KDE;`, so `smechdesktop-polkit-agent` starts it. |
| Screen lock | `libkscreenlocker6` (linked by KWin) | `libkscreenlocker6` | `loginctl lock-session` (Meta+L). To be confirmed on a real seat. |
| Idle | `swayidle` (`ext-idle-notify-v1`) | `swayidle` (Recommends) | Locks after 10 minutes and before sleep. |
| Portals | `xdg-desktop-portal-kde` (+ `-gtk`) | `xdg-desktop-portal-kde` | `portals/smechdesktop-portals.conf`. |
| Qt look and feel | `plasma-integration`, Breeze | `plasma-integration`, `breeze` | Selected with `QT_QPA_PLATFORMTHEME=kde`, because `XDG_CURRENT_DESKTOP` is `SmechDesktop`, not `KDE`. |
| Autostart | `dex`, else the built-in runner in `smechdesktop-autostart` | `dex` (Recommends) | Entries are scoped with `OnlyShowIn=SmechDesktop;`. |
| Tray icons (StatusNotifierItem host) | SmechBar | `smechbar` | Owns `org.kde.StatusNotifierWatcher` and renders the apps' dbusmenu menus; works next to Plasma's watcher when one is running. |

## Not covered yet

A terminal and a network applet are the user's choice (`konsole` is not a dependency). Signing out ends the session
with `loginctl terminate-session`; programs are not asked to save first (that lives in plasmashell/ksmserver).

## KWin version policy

SmechDesktop runs its own KWin: **`kwin-smechdesktop`**, stock upstream KWin 6.6.x (currently 6.6.7) with one packaging patch
that lowers the required Plasma-internal library version to what Ubuntu 26.04 has. It is installed in the private prefix
`/usr/lib/kwin-smechdesktop` and shares no file with Plasma's `kwin-*` packages, so a newer KWin arriving with Plasma never
conflicts with it. `smechdesktop-generic` depends on it, and the old archive pin on `kwin-wayland` is gone.

- The session script uses the private KWin when it exists (`SMECHDESKTOP_KWIN_PREFIX` changes the prefix,
  `SMECHDESKTOP_KWIN` picks any binary). It adds the private Qt plugin, QML and data directories to `QT_PLUGIN_PATH`,
  `QML_IMPORT_PATH` and `XDG_DATA_DIRS` for KWin only; `smechdesktop-autostart` restores the original values, so programs
  started in the session never see them.
- Both KWins register `org.kde.KWin` on the session bus, so only one runs per login, which suits two separate sessions.
- Settings are shared: KWin reads `~/.config/kwinrc` like any KWin. System Settings modules for KWin are not built here.
- The 6.6 series is the one under KDE's long-term-support effort; the SmechDesktop release calendar is in
  `docs/SUPPORT-POLICY.md`.
- **Not yet checked:** building `kwin-smechdesktop` on Debian forky, where KDE Frameworks are newer than KWin 6.6 expects
  (it may need patches).
- Owning the build means owning KWin security updates: the distribution's security team does not cover this package.

## Plasma versions

Protocol facts in this repository were read from the KWin **6.6.7** source (Ubuntu 26.04). Debian
forky/sid currently ships KWin 6.7.4 (a different series from the one SmechDesktop runs). `make check-runtime` repeats the protocol checks on whatever
KWin is installed; run it after each KWin update.
