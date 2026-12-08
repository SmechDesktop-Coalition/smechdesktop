# SmechDesktop

A small standalone Linux desktop that uses **KWin (`kwin_wayland`)** as compositor and window
manager and does **not** run `plasmashell`. Packaged for **Debian and Ubuntu only**.

Status: initial scaffolding. The session, portals, KWin defaults, autostart and verification work;
there is **no taskbar yet** (see `winbar-wayland/PLAN.md`), so on its own the session is a bare
KWin desktop with a wallpaper, notifications, a launcher key (Meta+Space) and window management.

## Layout

```
session/               smechdesktop.desktop           Wayland session entry (/usr/share/wayland-sessions)
bin/                   smechdesktop-session           session entry point: identity, D-Bus, kwin_wayland
libexec/               smechdesktop-autostart         KWin's session client: env hand-off + XDG autostart
                       smechdesktop-launcher/-polkit-agent/-wallpaper   small helpers
portals/               smechdesktop-portals.conf      xdg-desktop-portal backend choice
config/xdg/            kwinrc, kglobalshortcutsrc, mako/, autostart/*.desktop   defaults (OnlyShowIn=SmechDesktop;)
config/applications/   launcher and lock entries bound to shortcuts
branding/              everything Smech-branded (mascot icons, branding.conf); installed only by smechdesktop-branded
winbar-wayland/        PLAN.md, LICENSES.md, protocol probe, CMake skeleton, KWin permission .desktop
docs/                  COMPONENTS.md (what replaces plasmashell), PROTOCOLS.md (KWin facts)
debian/                packaging for Debian and Ubuntu
packaging/             notes on the packaging policy (Debian and Ubuntu only)
tests/verify.sh        static and runtime verification
```

## Packages (Debian and Ubuntu)

| Package | What it is |
|---|---|
| **`smechdesktop-branded`** | **The actual SmechDesktop experience**: the generic desktop plus the Smech branding (mascot icons, branding file). Install this one. |
| `smechdesktop-generic` | The complete desktop with no branding at all: session, scripts, KWin/shortcut defaults, autostart, portals and the helper apps. For derivatives, or if you do not want the branding. |

`branded` contains only the branding and depends on `generic`; `generic` never depends on `branded`. Components read their
branding through `libexec/smechdesktop-brand`, so installing `smechdesktop-branded` is the only difference between the two
(see `branding/README.md`). Today the branding is the mascot (start-button icon) and the background color; wallpaper and
further theming are added to `branding/` as the artwork exists.

**KWin:** pinned to the 6.6 series of the distribution's `kwin-wayland` (Ubuntu 26.04 has 6.6.7). Debian forky has 6.7, so
the packages do not install there yet. A SmechDesktop-owned build, `kwin-smechdesktop` (stock KWin kept separate from Plasma's
KWin), is planned to remove that limit (see `docs/COMPONENTS.md`).

## Identity

The session exports `XDG_CURRENT_DESKTOP=SmechDesktop`, `XDG_SESSION_DESKTOP=SmechDesktop`,
`DESKTOP_SESSION=SmechDesktop` and `XDG_SESSION_TYPE=wayland`, which is what `fastfetch`, portals
and desktop-aware apps read. It also sets `QT_QPA_PLATFORMTHEME=kde` so Qt apps still use the KDE
platform theme.

## Try it

```sh
make check            # static checks, nothing needs to be installed
make check-runtime    # starts a headless KWin and checks the live protocols (needs kwin-wayland)
bin/smechdesktop-session --dry-run     # print the environment and the kwin command
bin/smechdesktop-session --virtual     # headless KWin, no GPU or seat needed
bin/smechdesktop-session --nested      # KWin as a window inside another Wayland session
sudo make install && log out          # real session: pick "SmechDesktop" in the display manager
make deb              # Debian/Ubuntu packages (generic, branded)
make check-packages   # after make deb: generic has no branding, branded has it
```

## Verification steps (what to expect)

1. `make check`: session file keys, the four exported variables (in both scripts), no `plasmashell`
   outside comments, every autostart entry scoped with `OnlyShowIn=SmechDesktop;`, the autostart
   runner starting and skipping entries correctly, the portal file, and `fastfetch` showing the desktop name.
2. `make check-runtime`: KWin starts through the session script, `org.kde.KWin` appears on the bus,
   `plasmashell` is not running, `zwlr_layer_shell_v1` is offered, and the KDE window-management protocol is
   withheld from an ordinary client.
3. By hand on a real seat: choose SmechDesktop at the login screen; `echo $XDG_CURRENT_DESKTOP`;
   `fastfetch`; `pgrep plasmashell` prints nothing; Meta+Space opens the launcher; Meta+L locks.

## License

`GPL-3.0-or-later` (see `LICENSES/GPL-3.0-or-later.txt`). The Winbar port is bound by upstream Winbar's GPL-3.0: see `winbar-wayland/LICENSES.md`.
