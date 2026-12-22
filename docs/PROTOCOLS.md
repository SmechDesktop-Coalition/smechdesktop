# Wayland protocols and D-Bus interfaces on KWin

Read from the KWin 6.6.7 source (`src/wayland/CMakeLists.txt`, `src/wayland_server.cpp`,
`src/dbusinterface.cpp`). Do not assume wlroots behavior: check here or with
`build/smechdesktop-wl-globals` on the running compositor.

## Present (a plain client may use them)

- `zwlr_layer_shell_v1`: panels, wallpaper, launchers, notification popups (this is what `smechdesktop-desktop`, `fuzzel`, `mako` use).
- `xdg_wm_base`, `zxdg_decoration_manager_v1`, `xdg_activation_v1`, `xdg_toplevel_icon_v1`, `xdg_toplevel_drag_v1`,
  `wp_fractional_scale_manager_v1`, `wp_viewporter`, `wp_cursor_shape_manager_v1`, `wp_security_context_manager_v1`.
- `ext_idle_notifier_v1` and `zwp_idle_inhibit_manager_v1` (idle handling), `ext_data_control_manager_v1` (clipboard managers).
- `org_kde_kwin_blur_manager`, `org_kde_kwin_contrast_manager`, `org_kde_kwin_shadow_manager`, `org_kde_kwin_slide_manager` (KDE effects).
- `kde_output_management_v2`, `kde_output_device_v2`, `org_kde_plasma_virtual_desktop_management` (outputs and desktops).

## Present but permission-gated (client's `.desktop` needs `X-KDE-Wayland-Interfaces`)

`org_kde_plasma_window_management` (the task list), `org_kde_kwin_fake_input`, `zkde_screencast_unstable_v1`,
`org_kde_plasma_activation_feedback`, `kde_lockscreen_overlay_v1`. The gate is the `interfacesBlackList` in
`wayland_server.cpp`; `KWIN_WAYLAND_NO_PERMISSION_CHECKS=1` disables it and must never be set in a real session.

## Absent in 6.6.7

`zwlr_foreign_toplevel_manager_v1`, `ext_foreign_toplevel_list_v1`, `zwlr_output_management_v1`,
`zwlr_screencopy_unstable_v1` (use PipeWire/portal screencasting instead of `grim`).

## D-Bus

| Name / path | Interface | Use |
|---|---|---|
| `org.kde.KWin` `/KWin` | `org.kde.KWin` | reconfigure, current desktop, support information |
| `org.kde.KWin` `/Compositor` | `org.kde.kwin.Compositing` | compositing state |
| `org.kde.KWin` `/VirtualDesktopManager` | `org.kde.KWin.VirtualDesktopManager` | desktops |
| `org.kde.KWin` `/Effects` | `org.kde.kwin.Effects` | effect control |
| `org.kde.KWin` `/WindowsRunner` | `org.kde.krunner1` | search windows by name (`Match`, `Run`, `Actions`); a runner plugin, not a task list |
| `org.kde.kglobalaccel` | `org.kde.KGlobalAccel` | shortcut registration (daemon `kglobalacceld`) |
| `org.freedesktop.login1` | `Manager`, `Session` | lock, suspend, power |

`org.kde.krunner1` is the interface that **runner plugins** implement. A launcher that wants KRunner results
hosts runners with `libkf6runner`; it does not call this interface on a "KRunner daemon".
