#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 Smech
#
# Verification for SmechDesktop.
#   tests/verify.sh            static checks: files, session file, env vars, autostart scoping,
#                              no plasmashell, portal config (needs nothing installed)
#   tests/verify.sh runtime    starts a headless kwin_wayland through bin/smechdesktop-session
#                              --virtual inside a private D-Bus session and checks, on the live
#                              compositor: org.kde.KWin is on the bus, plasmashell is NOT running,
#                              layer-shell is offered, wlroots foreign-toplevel is not, and the
#                              KDE window-management protocol is withheld from a plain client.
set -u
here=$(cd "$(dirname "$0")/.." && pwd)
cd "$here" || exit 2
fail=0
ok()   { printf 'ok    %s\n' "$*"; }
bad()  { printf 'FAIL  %s\n' "$*"; fail=1; }
skip() { printf 'skip  %s\n' "$*"; }
check() { local d=$1; shift; if "$@" >/dev/null 2>&1; then ok "$d"; else bad "$d"; fi; }

static_checks() {
    for f in session/smechdesktop.desktop bin/smechdesktop-session libexec/smechdesktop-autostart \
             libexec/smechdesktop-launcher libexec/smechdesktop-polkit-agent libexec/smechdesktop-wallpaper libexec/smechdesktop-brand \
             portals/smechdesktop-portals.conf config/xdg/kwinrc config/xdg/kglobalshortcutsrc \
             winbar-wayland/PLAN.md winbar-wayland/LICENSES.md winbar-wayland/CMakeLists.txt; do
        check "file exists: $f" test -f "$f"
    done

    check "generic Winbar entry uses a neutral icon (no Smech artwork)" grep -qx 'Icon=start-here' winbar-wayland/data/smechdesktop-winbar.desktop
    check "branding.conf sets the mascot as start icon" grep -qx 'StartIcon=smechdesktop-mascot' branding/smech/xdg/smechdesktop-branding.conf
    for sz in 16 22 24 32 48 64 96 128 256 512; do
        png=branding/smech/icons/hicolor/${sz}x${sz}/apps/smechdesktop-mascot.png
        if [ -f "$png" ] && [ "$(od -An -tx1 -N8 "$png" | tr -d ' \n')" = 89504e470d0a1a0a ]; then ok "mascot icon ${sz}px is a PNG"
        else bad "mascot icon ${sz}px missing or not a PNG"; fi
    done
    check "man page exists" test -f man/smechdesktop-session.1
    check "no mascot art outside branding/" sh -c '! find . -path ./branding -prune -o -path ./.git -prune -o -name "*mascot*" -type f -print | grep -q .'
    # Branding lookup: neutral default without branding.conf, Smech values when the branding directory is on XDG_CONFIG_DIRS.
    b=$(env XDG_CONFIG_HOME=/nonexistent XDG_CONFIG_DIRS=/nonexistent libexec/smechdesktop-brand StartIcon start-here)
    [ "$b" = start-here ] && ok "brand lookup falls back to the neutral default" || bad "brand lookup default: '$b'"
    b=$(env XDG_CONFIG_HOME=/nonexistent XDG_CONFIG_DIRS="$here/branding/smech/xdg" libexec/smechdesktop-brand StartIcon start-here)
    [ "$b" = smechdesktop-mascot ] && ok "brand lookup returns the Smech start icon when branding is installed" || bad "brand lookup branded: '$b'"

    s=session/smechdesktop.desktop
    for kv in 'Name=SmechDesktop' 'DesktopNames=SmechDesktop' 'Exec=smechdesktop-session' \
              'TryExec=smechdesktop-session' 'Type=Application'; do
        check "session file has $kv" grep -qx "$kv" "$s"
    done
    if command -v desktop-file-validate >/dev/null 2>&1; then
        # Two messages are expected and deliberate: "DesktopNames" (read by every display manager) and
        # OnlyShowIn=SmechDesktop (must equal XDG_CURRENT_DESKTOP to match; an X- prefix would never match).
        # Anything else the validator reports is a real failure.
        vout=$(desktop-file-validate "$s" config/xdg/autostart/*.desktop config/applications/*.desktop winbar-wayland/data/*.desktop 2>&1 \
            | grep -v 'key "DesktopNames" in group' \
            | grep -v 'for key "OnlyShowIn" in group "Desktop Entry" contains an unregistered value "SmechDesktop"')
        if [ -z "$vout" ]; then ok "desktop-file-validate (only the two deliberate extensions reported)"
        else bad "desktop-file-validate: $vout"; fi
    else skip "desktop-file-validate not installed (package desktop-file-utils)"; fi

    for f in bin/smechdesktop-session libexec/*; do check "sh -n $f" sh -n "$f"; done
    if command -v shellcheck >/dev/null 2>&1; then
        check "shellcheck scripts" shellcheck -s sh bin/smechdesktop-session libexec/*
    else skip "shellcheck not installed"; fi

    out=$(env -u DBUS_SESSION_BUS_ADDRESS bin/smechdesktop-session --dry-run 2>&1)
    for kv in XDG_CURRENT_DESKTOP=SmechDesktop XDG_SESSION_DESKTOP=SmechDesktop \
              DESKTOP_SESSION=SmechDesktop XDG_SESSION_TYPE=wayland; do
        if printf '%s\n' "$out" | grep -qx "$kv"; then ok "session exports $kv"; else bad "session exports $kv"; fi
    done
    for kv in XDG_CURRENT_DESKTOP=SmechDesktop XDG_SESSION_DESKTOP=SmechDesktop \
              DESKTOP_SESSION=SmechDesktop XDG_SESSION_TYPE=wayland; do
        check "autostart exports $kv" grep -q "^export $kv\$" libexec/smechdesktop-autostart
    done
    printf '%s\n' "$out" | grep -q '^exec: .*kwin_wayland.* --exit-with-session=.*smechdesktop-autostart' \
        && ok "session execs kwin_wayland with the autostart client" || bad "session exec line: $out"

    if grep -rnEv '^\s*#' bin libexec config/xdg config/applications 2>/dev/null | grep -i plasmashell; then
        bad "plasmashell is referenced outside comments"
    else ok "no plasmashell references outside comments"; fi

    for f in config/xdg/autostart/*.desktop; do
        check "OnlyShowIn=SmechDesktop; in $(basename "$f")" grep -qx 'OnlyShowIn=SmechDesktop;' "$f"
    done
    check "portal config has [preferred] and default" sh -c "grep -qx '\[preferred\]' portals/smechdesktop-portals.conf && grep -q '^default=' portals/smechdesktop-portals.conf"

    # Built-in autostart runner: an entry scoped to SmechDesktop runs, one scoped to KDE does not.
    tmp=$(mktemp -d); mkdir -p "$tmp/autostart"
    printf '[Desktop Entry]\nType=Application\nName=a\nExec=touch %s/ran-smech\nOnlyShowIn=SmechDesktop;\n' "$tmp" > "$tmp/autostart/a.desktop"
    printf '[Desktop Entry]\nType=Application\nName=b\nExec=touch %s/ran-kde\nOnlyShowIn=KDE;\n' "$tmp" > "$tmp/autostart/b.desktop"
    printf '[Desktop Entry]\nType=Application\nName=c\nExec=touch %s/ran-missing\nTryExec=no-such-binary-xyz\nOnlyShowIn=SmechDesktop;\n' "$tmp" > "$tmp/autostart/c.desktop"
    env -u DBUS_SESSION_BUS_ADDRESS SMECHDESKTOP_NO_DEX=1 SMECHDESKTOP_SKIP_DBUS_ENV=1 SMECHDESKTOP_SHARE="$tmp" \
        XDG_CONFIG_DIRS="$tmp" timeout 3 libexec/smechdesktop-autostart >/dev/null 2>&1
    [ -e "$tmp/ran-smech" ] && ok "built-in runner starts SmechDesktop-scoped entry" || bad "built-in runner did not start the SmechDesktop entry"
    [ ! -e "$tmp/ran-kde" ] && ok "built-in runner skips KDE-only entry" || bad "built-in runner ran a KDE-only entry"
    [ ! -e "$tmp/ran-missing" ] && ok "built-in runner honours TryExec" || bad "built-in runner ignored TryExec"
    rm -rf "$tmp"

    if command -v fastfetch >/dev/null 2>&1; then
        # fastfetch fills "DE" only for desktop names it knows; for an unknown name it shows the name on the "WM" line.
        de=$(XDG_CURRENT_DESKTOP=SmechDesktop XDG_SESSION_TYPE=wayland fastfetch --pipe --logo none --structure DE:WM 2>/dev/null | tr '\n' ';')
        case "$de" in *SmechDesktop*) ok "fastfetch reports: $de" ;; *) bad "fastfetch does not show SmechDesktop: '$de'" ;; esac
    else skip "fastfetch not installed"; fi
}

runtime_inner() {
    export XDG_RUNTIME_DIR; XDG_RUNTIME_DIR=$(mktemp -d); chmod 700 "$XDG_RUNTIME_DIR"
    probe=${PROBE:-build/smechdesktop-wl-globals}
    [ -x "$probe" ] || { bad "probe not built (run: make probe)"; return; }
    "$here/bin/smechdesktop-session" --virtual >"$XDG_RUNTIME_DIR/session.log" 2>&1 &
    spid=$!
    sock=""
    for _ in $(seq 1 60); do
        sock=$(cd "$XDG_RUNTIME_DIR" && ls -d wayland-[0-9]* 2>/dev/null | grep -v '\.lock$' | head -1)
        [ -n "$sock" ] && break; sleep 0.5
    done
    if [ -z "$sock" ]; then bad "kwin_wayland did not create a Wayland socket"; sed 's/^/  | /' "$XDG_RUNTIME_DIR/session.log" | tail -20; kill $spid 2>/dev/null; return; fi
    ok "kwin_wayland is listening on $sock"
    export WAYLAND_DISPLAY=$sock
    sleep 2
    kb=0; for _ in $(seq 1 30); do busctl --user list 2>/dev/null | grep -q '^org.kde.KWin ' && { kb=1; break; }; sleep 0.5; done
    [ "$kb" = 1 ] && ok "org.kde.KWin is on the session bus" || bad "org.kde.KWin not on the session bus (waited 15 s)"
    # Qt clients (the polkit agent, all KDE apps) can only start under KWin when Qt's xdg-shell integration plugin is
    # installed (package libqt6wlshellintegration6); without it they fail with "No shell integration named xdg-shell".
    # (The polkit agent also needs a logind login session to register, which a headless test does not have.)
    if ls /usr/lib/*/qt6/plugins/wayland-shell-integration/libxdg-shell.so /usr/lib/qt6/plugins/wayland-shell-integration/libxdg-shell.so 2>/dev/null | grep -q .; then
        ok "Qt's xdg-shell integration plugin is installed (Qt clients can start under KWin)"
    else
        bad "Qt xdg-shell integration plugin missing: Qt clients cannot start (install libqt6wlshellintegration6)"
    fi
    pgrep -u "$(id -u)" -x plasmashell >/dev/null && bad "plasmashell is running" || ok "plasmashell is not running"
    pgrep -u "$(id -u)" -x kwin_wayland >/dev/null && ok "kwin_wayland process is running" || bad "kwin_wayland process missing"
    "$probe" > "$XDG_RUNTIME_DIR/globals.txt" 2>"$XDG_RUNTIME_DIR/probe.err" || true
    echo "  globals offered to a plain client: $(wc -l < "$XDG_RUNTIME_DIR/globals.txt")"
    "$probe" --require zwlr_layer_shell_v1,xdg_wm_base,wl_compositor,zxdg_decoration_manager_v1 >/dev/null 2>&1 \
        && ok "layer-shell, xdg-shell and decorations are offered" || bad "required protocols missing (see globals.txt)"
    "$probe" --forbid zwlr_foreign_toplevel_manager_v1,ext_foreign_toplevel_list_v1 >/dev/null 2>&1 \
        && ok "no foreign-toplevel protocol (as found in the 6.6.7 source)" \
        || echo "note  a foreign-toplevel protocol IS offered by this KWin: PLAN.md section 2 must be updated"
    "$probe" --forbid org_kde_plasma_window_management >/dev/null 2>&1 \
        && ok "org_kde_plasma_window_management is withheld from a plain client (permission gate)" \
        || bad "plasma window management offered without permission"
    cp "$XDG_RUNTIME_DIR/globals.txt" "${VERIFY_GLOBALS_OUT:-/tmp/smechdesktop-globals.txt}" 2>/dev/null
    kill $spid 2>/dev/null; sleep 1; pkill -u "$(id -u)" -x kwin_wayland 2>/dev/null
    rm -rf "$XDG_RUNTIME_DIR"
}

case "${1:-static}" in
    static) static_checks ;;
    runtime)
        for t in kwin_wayland dbus-run-session busctl; do
            command -v "$t" >/dev/null 2>&1 || { echo "runtime test needs $t"; exit 2; }
        done
        if [ -z "${VERIFY_INNER:-}" ]; then
            exec env VERIFY_INNER=1 dbus-run-session -- bash "$0" runtime
        fi
        runtime_inner ;;
    *) echo "usage: $0 [static|runtime]"; exit 2 ;;
esac
[ "$fail" = 0 ] && echo "ALL CHECKS PASSED" || echo "SOME CHECKS FAILED"
exit "$fail"
