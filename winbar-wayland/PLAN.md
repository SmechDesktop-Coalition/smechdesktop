# Winbar for Wayland on KWin: porting plan

Status (2026-12-11): phases 1 to 3 are done in SmechBar 0.2.0 (layer-shell bar, task buttons with pins and window
lists, system tray with dbusmenu, clock), packaged as `smechbar`. Phase 4 (start menu, search, session actions, Meta key),
phase 5 (settings, theming, HiDPI) and the autopkgtest part of phase 6 are open. The sections below were written
as a plan before that code existed; facts marked **verified** were read from
KWin 6.6.7, plasma-wayland-protocols 1.20.0 and jmanc3/winbar on 2026-12-08; everything else
is a design decision or an assumption and is labeled as such.

## 1. What Winbar is today (verified)

Upstream `jmanc3/winbar` is a C++ Windows-10-style panel for **X11**, licensed GPL-3.0
(`LICENSE.md` is the GPL-3 text). It talks to the X server directly: its CMake links
`x11`, `xcomposite`, `xrender`, `xdamage`, `xcb`, `xcb-ewmh`, `xcb-icccm`, `xcb-record`,
`xkbcommon-x11`, plus `pangocairo`/`cairo` for drawing and `libpulse` for audio. Its source
has its own `taskbar.cpp`, `systray.cpp`, `notifications.cpp`, `simple_dbus.cpp`,
`app_menu.cpp`, `search_menu.cpp`, `wifi_backend.cpp` (wpa_supplicant control socket),
`volume_menu.cpp` and more.

Consequences:

- Everything that touches windows, input, the tray, screen geometry or compositing is
  X11-specific and must be replaced. Drawing (cairo/pango) and the menu/widget logic can survive.
- Its Wi-Fi backend speaks wpa_supplicant. SmechOS uses IWD, so that backend needs an
  IWD (D-Bus) implementation.
- A straight "recompile for Wayland" is not possible. This is a port of the UI, not a patch.

## 2. What KWin gives a taskbar (verified in KWin 6.6.7)

| Need | Mechanism | Notes |
|---|---|---|
| Dock at the screen edge | `zwlr_layer_shell_v1` (implemented in `src/wayland/layershell_v1.cpp`) | KWin does implement this wlroots protocol. It is not on KWin's permission blacklist. Anchor bottom + exclusive zone. Whether KWin turns the exclusive zone into a work-area strut must be tested (phase 1). |
| Window list, activate, minimize, close | `org_kde_plasma_window_management` v20 (plasma-wayland-protocols) | KDE-private and **gated**: KWin gives it only to clients whose `.desktop` file lists it in `X-KDE-Wayland-Interfaces` (or when `KWIN_WAYLAND_NO_PERMISSION_CHECKS=1`, never to be used in production). See `data/smechdesktop-winbar.desktop`. |
| Virtual desktops | `org_kde_plasma_virtual_desktop` and `org.kde.KWin.VirtualDesktopManager` (D-Bus) | |
| Standard toplevel listing | none | `ext-foreign-toplevel-list` and `wlr-foreign-toplevel-management` are **absent** from KWin 6.6.7's protocol list. Do not build on either. Re-check on every KWin major release. |
| Scripting / D-Bus control | `org.kde.KWin` (`/KWin`, `/Compositor`, `/VirtualDesktopManager`, `/Plugins`), plus `/Scripting` | Fallback for window actions if the private protocol is withdrawn. |
| Window search by name | `org.kde.krunner1` at `org.kde.KWin /WindowsRunner` (KWin ships a runner plugin) | This is the *runner plugin* interface (`Match`, `Run`, `Actions`). It is a search source, not a task list. To host runners in a start-menu search box, use `libkf6runner` (`KRunner::RunnerManager`). |
| Idle / lock | `ext-idle-notify-v1`, `idle-inhibit`; KWin links `libkscreenlocker` (logind integration in its `logind.cpp`) | Outside Winbar's scope; handled by `swayidle` + `loginctl lock-session`. The end-to-end lock needs a real seat (not the headless test) and is still to be confirmed. |

Protocol claims can be re-verified on a running KWin with
`smechdesktop-wl-globals --require zwlr_layer_shell_v1 --forbid zwlr_foreign_toplevel_manager_v1`
(`tests/verify.sh runtime` does exactly that).

## 3. What KWin does not give us (no plasmashell)

- **StatusNotifierItem host.** Tray icons are shown by whoever owns
  `org.kde.StatusNotifierWatcher`; with no plasmashell, Winbar must provide the watcher and the
  host, and render `com.canonical.dbusmenu` menus. (`libkf6statusnotifieritem` is the *item*
  side only.) This is the largest single piece of new work.
- **Notifications:** run `mako` (or any `org.freedesktop.Notifications` server). Winbar's
  `notifications.cpp` idea (own server) is optional later.
- **Wallpaper, launcher, polkit, idle:** `swaybg`, `fuzzel`, `polkit-kde-agent-1`, `swayidle`.

## 4. Architecture decision

Two ways to build the client; **recommendation: A**.

- **A. C++ + libwayland + cairo/pango (closest to upstream).** Generate protocol glue with
  `wayland-scanner` from KWin's `wlr-layer-shell-unstable-v1.xml` and plasma-wayland-protocols'
  `plasma-window-management.xml`. Keeps upstream's drawing code and menu logic, so the fork is a
  genuine fork. Costs: input (xkbcommon, wl_seat), buffers (wl_shm), HiDPI (`wp_fractional_scale`)
  and accessibility must be written by hand.
- **B. Qt 6 + Qt Quick + LayerShellQt (`layer-shell-qt`).** Faster to a pretty, accessible UI and
  gets HiDPI and input for free, but discards upstream's drawing code, so it becomes a rewrite
  that only borrows the design.

Open question for the owner: A (fork) or B (rewrite)? The rest of this plan is written for A.

## 5. Layout (bottom taskbar)

`[launcher button] [pinned + running window buttons ...] <spacer> [tray] [volume] [network] [clock]`

- **Launcher (start) button.** Leftmost button; click or the Meta key toggles the start menu. Its icon name comes from
  the key `StartIcon` of `smechdesktop-branding.conf` (found through `XDG_CONFIG_DIRS`) and defaults to the theme icon
  `start-here`, so the *generic* desktop shows a neutral icon. The *branded* desktop (package `smechdesktop-branded`)
  sets `StartIcon=smechdesktop-mascot`, the Smech mascot (`branding/smech/icons/`, CC-BY-SA-4.0, 10 sizes from 16 to
  512 px). The mascot has a thick outline and warm orange-brown colors, so draw hover and pressed states in a neutral or
  cool color and keep the icon square. A hand-simplified 16/22 px mascot is wanted (`branding/smech/icons/README.md`).

- Layer: `top` (above windows' normal layer, below lock screen); anchor bottom|left|right; exclusive zone = bar height.
- Window button: icon (from the window's `app_id` -> `.desktop`), title tooltip, active/minimized
  state from the window-management protocol, click = activate / minimize, middle = close, right = menu.
- Start menu: app grid from XDG `.desktop` files, search via `libkf6runner`, session actions
  (lock, logout, suspend, power off) via logind and `org.kde.LogoutPrompt` equivalents (to be decided).
- Meta key: the start menu program (`winbar-wl`) registers Meta alone as a global shortcut over D-Bus (`org.kde.KGlobalAccel` `doRegister` and `setShortcut`) and opens the menu when `globalShortcutPressed` arrives. KWin 6 does not read `[ModifierOnlyShortcuts]` from kwinrc, and kglobalacceld here does not read the `[services]` entries of the system `kglobalshortcutsrc`, so neither can carry this shortcut
  (already in `config/xdg/kwinrc`); Winbar owns that D-Bus name.

## 6. Phases and exit criteria

| Phase | Work | Exit criterion |
|---|---|---|
| 0 | Audit upstream: per-file license headers, `lib/` and `wpa_ctrl/` third-party code, what is reusable | Written audit in `LICENSES.md`; decision A or B |
| 1 | Protocol spike: probe tool (done), layer-shell bar of fixed height, window list printed to stdout | Bar visible on KWin; exclusive zone shrinks maximized windows (or documented as not); window titles listed |
| 2 | Task buttons: icons, activate/minimize/close, multi-monitor | Click a button, the right window activates |
| 3 | Tray: StatusNotifierWatcher + host + dbusmenu; clock | A Telegram/nm-applet-style icon appears and its menu works |
| 4 | Start menu, search, session actions, Meta key | Meta opens the menu; apps launch |
| 5 | Settings, theming, HiDPI, IWD Wi-Fi/volume widgets, a11y pass | Usable daily on a laptop |
| 6 | Packaging, autopkgtest, KWin-bump CI | `.deb` for Debian and Ubuntu builds and installs in a clean chroot |

## 7. Risks

| Risk | Mitigation |
|---|---|
| `org_kde_plasma_window_management` is KDE-private and may change | Pin to plasma-wayland-protocols version; isolate behind one interface; D-Bus/scripting fallback; test in CI on each KWin release |
| Permission gate rejects the client | Ship the `X-KDE-Wayland-Interfaces` desktop file; probe test |
| Tray/dbusmenu work is bigger than the bar | Phase 3 is its own milestone; ship a bar without tray first |
| Upstream GPL-3 code mixed with KWin-adjacent code | Talk to KWin only over protocols and D-Bus (no linking); see `LICENSES.md` |
| Scope creep from upstream's many widgets (chat, wifi, bluetooth) | Port only what phases 2 to 5 list |

## 8. Packaging targets

Debian and Ubuntu only (`.deb`). The taskbar becomes the binary package `smechdesktop-winbar`
in the same source package once it exists; until then `debian/` builds only
`smechdesktop-generic`. No RPM, PKGBUILD or `.spkg` targets are planned.
