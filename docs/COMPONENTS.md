# What replaces plasmashell

SmechDesktop runs `kwin_wayland` as the compositor and window manager and does **not** start
`plasmashell`. Everything plasmashell normally supplies has to come from somewhere else.
All names below exist as packages in Debian forky/sid and Ubuntu 26.04 ("resolute")
(checked 2026-12-08).

| Job | Provided by | Package | Notes |
|---|---|---|---|
| Compositor, window manager, decorations, desktop switching | `kwin_wayland` | `kwin-wayland` **(6.6 series only)** | Started through `kwin_wayland_wrapper`, as Plasma's own unit does. Pinned to the archive's 6.6 series (`>= 4:6.6.0~, << 4:6.7~`) so every install runs the same KWin. |
| Global shortcuts | `kglobalacceld` | `kglobalacceld` | D-Bus activated by KWin. Defaults in `config/xdg/kglobalshortcutsrc`. |
| Wallpaper | `swaybg` on the layer-shell background layer | `swaybg` (Recommends) | KWin implements `zwlr_layer_shell_v1`. |
| Taskbar, tray, start menu | Winbar port | `smechdesktop-winbar` (future) | See `winbar-wayland/PLAN.md`. Until then there is no panel. |
| Application launcher | `fuzzel` (or `krunner`/`wofi`) via `smechdesktop-launcher` | `fuzzel` (Recommends) | Bound to Meta+Space. |
| Notifications | `mako` | `mako-notifier` (Recommends) | Any `org.freedesktop.Notifications` server works. |
| Polkit agent | `polkit-kde-agent-1` | `polkit-kde-agent-1` | Its own autostart entry is `OnlyShowIn=KDE;`, so `smechdesktop-polkit-agent` starts it. |
| Screen lock | `libkscreenlocker6` (linked by KWin) | `libkscreenlocker6` | `loginctl lock-session` (Meta+L). To be confirmed on a real seat. |
| Idle | `swayidle` (`ext-idle-notify-v1`) | `swayidle` (Recommends) | Locks after 10 minutes and before sleep. |
| Portals | `xdg-desktop-portal-kde` (+ `-gtk`) | `xdg-desktop-portal-kde` | `portals/smechdesktop-portals.conf`. |
| Qt look and feel | `plasma-integration`, Breeze | `plasma-integration`, `breeze` | Selected with `QT_QPA_PLATFORMTHEME=kde`, because `XDG_CURRENT_DESKTOP` is `SmechDesktop`, not `KDE`. |
| Autostart | `dex`, else the built-in runner in `smechdesktop-autostart` | `dex` (Recommends) | Entries are scoped with `OnlyShowIn=SmechDesktop;`. |
| Tray icons (StatusNotifierItem host) | Winbar (planned) | | Nothing owns `org.kde.StatusNotifierWatcher` until Winbar exists. |

## Not covered yet

A file manager, terminal, settings app and network applet are the user's choice (`dolphin`, `konsole`,
`systemsettings` are not dependencies). Session logout is not wired up: `loginctl terminate-session`
works, but there is no logout dialog (that lives in plasmashell/ksmserver).

## KWin version policy

**Now:** SmechDesktop is pinned to the **KWin 6.6 series** from the distribution archive (`kwin-wayland >= 4:6.6.0~,
<< 4:6.7~`). Ubuntu 26.04 ships 6.6.7, so the packages install there. Debian forky/sid ships 6.7.4, so they do **not**
install on Debian yet.

**Planned (not started): `kwin-smechdesktop`.** A KWin build owned by SmechDesktop: stock KWin 6.6.x, kept separate from
Plasma's own `kwin-wayland`/`kwin-common`, so that a newer KWin arriving with Plasma never conflicts with it and the
version is the same on Debian and Ubuntu. When it exists, `smechdesktop-generic` depends on `kwin-smechdesktop` and the
archive pin above is removed. Things to settle when it is built (none decided yet):

- It must not share any file path with Plasma's KWin (own install prefix, own plugin directory, own D-Bus and systemd
  unit names), and the session must point Qt and the loader at that prefix.
- Both KWins register `org.kde.KWin` on the session bus, so only one runs per login, which suits two separate sessions.
- KWin 6.6 is built against KDE Frameworks, KDecoration, Qt and kglobalacceld from the archive; on Debian forky those are
  newer than 6.6 expects, so the build may need patches.
- Owning the build means owning KWin security updates (the distribution's security team will not cover it).

## Plasma versions

Protocol facts in this repository were read from the KWin **6.6.7** source (Ubuntu 26.04). Debian
forky/sid currently ships KWin 6.7.4 (outside the pin). `make check-runtime` repeats the protocol checks on whatever
KWin is installed; run it after each KWin update.
