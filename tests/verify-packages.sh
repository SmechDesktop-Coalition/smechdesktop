#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#
# Inspect the built .deb files (default directory: the parent of the source tree):
#   smechdesktop-generic   the complete desktop, no Smech branding, never depends on the branded package
#   smechdesktop-branded   only the Smech branding (mascot icons + branding config); depends on generic
# then run the branding lookup from the extracted packages, once with generic alone and once with branded added.
set -u
dir=${1:-..}
fail=0
ok()  { printf 'ok    %s\n' "$*"; }
bad() { printf 'FAIL  %s\n' "$*"; fail=1; }
deb() { ls "$dir"/"$1"_*_all.deb 2>/dev/null | head -1; }

G=$(deb smechdesktop-generic); B=$(deb smechdesktop-branded)
for p in G B; do [ -n "${!p}" ] && ok "built: $(basename "${!p}")" || bad "missing .deb for $p in $dir"; done
n=$(ls "$dir"/smechdesktop-*_all.deb 2>/dev/null | wc -l); [ "$n" = 2 ] && ok "exactly two binary packages" || bad "found $n smechdesktop .deb files (expected 2)"
[ "$fail" = 0 ] || { echo "SOME CHECKS FAILED"; exit 1; }

list() { dpkg-deb -c "$1" | awk '{print $6}'; }
dep()  { dpkg-deb -f "$1" Depends; }

list "$G" | grep -qi mascot && bad "generic contains mascot art" || ok "generic contains no mascot art"
list "$G" | grep -q 'smechdesktop-branding.conf' && bad "generic contains the branding file" || ok "generic contains no branding file"
for f in usr/bin/smechdesktop-session usr/share/wayland-sessions/smechdesktop.desktop usr/libexec/smechdesktop/smechdesktop-brand \
         usr/share/xdg-desktop-portal/smechdesktop-portals.conf usr/share/smechdesktop/xdg/kwinrc; do
    list "$G" | grep -q "$f" && ok "generic ships /$f" || bad "generic is missing /$f"
done
n=$(list "$B" | grep -c 'smechdesktop-mascot.png'); [ "$n" = 10 ] && ok "branded ships 10 mascot icon sizes" || bad "branded ships $n mascot icons (expected 10)"
list "$B" | grep -q 'usr/share/smechdesktop/xdg/smechdesktop-branding.conf' && ok "branded ships the branding file" || bad "branding file missing from branded"
for f in usr/share/color-schemes/SmechDesktop.colors usr/share/smechdesktop/wallpapers/smechdesktop.png usr/share/smechdesktop/xdg/kdeglobals; do
    list "$B" | grep -q "$f\$" && ok "branded ships the look file /$f" || bad "branded is missing /$f"
done
n=$(list "$B" | grep -vE '/usr/share/doc/|/usr/share/icons/|smechdesktop-branding.conf|/usr/share/color-schemes/SmechDesktop.colors$|/usr/share/smechdesktop/wallpapers/smechdesktop.png$|/usr/share/smechdesktop/xdg/kdeglobals$|/$' | grep -c .)
[ "$n" = 0 ] && ok "branded ships nothing but branding, the look files and docs" || bad "branded ships $n unexpected files"
dep "$B" | grep -q 'smechdesktop-generic (= ' && ok "branded depends on generic (same version)" || bad "branded dependencies wrong: $(dep "$B")"
dep "$G" | grep -q 'libqt6wlshellintegration6' && ok "generic depends on libqt6wlshellintegration6 (Qt apps need its xdg-shell plugin)" || bad "generic does not depend on libqt6wlshellintegration6"
dep "$G" | grep -q 'kwin-smechdesktop (>= 6.6.7)' && ok "generic depends on kwin-smechdesktop (>= 6.6.7)" || bad "kwin-smechdesktop dependency wrong: $(dep "$G" | tr ',' '
' | grep kwin)"
dep "$G" | grep -q 'kwin-wayland' && bad "generic still depends on or pins kwin-wayland" || ok "generic does not depend on Plasma's kwin-wayland"
dep "$G" | grep -q 'smechdesktop-branded' && bad "generic depends on branded" || ok "generic does not depend on branded"

# The settings app: a compiled package (any architecture), so it is not matched by the *_all.deb lookup above.
S=$(ls "$dir"/smechdesktop-settings_*.deb 2>/dev/null | head -1)
if [ -n "$S" ]; then
    ok "built: $(basename "$S")"
    for f in usr/bin/smechdesktop-settings usr/share/applications/smechdesktop-settings.desktop usr/share/icons/hicolor/scalable/apps/smechdesktop-settings.svg; do
        list "$S" | grep -q "$f\$" && ok "settings ships /$f" || bad "settings is missing /$f"
    done
    dpkg-deb -f "$G" Recommends | grep -q 'smechdesktop-settings' && ok "generic recommends the settings app" || bad "generic does not recommend smechdesktop-settings"
    list "$G" | grep -q 'smechdesktop-settings' && bad "generic ships settings files" || ok "generic ships no settings files"
    dpkg-deb -f "$S" Depends | grep -q 'smechdesktop-generic' && bad "settings depends on the desktop packages" || ok "settings does not depend on the desktop packages"
else
    bad "missing smechdesktop-settings .deb in $dir"
fi

D=$(ls "$dir"/smechdesktop-desktop_*.deb 2>/dev/null | head -1)
if [ -n "$D" ]; then
    ok "built: $(basename "$D")"
    list "$D" | grep -q 'usr/bin/smechdesktop-desktop$' && ok "desktop ships its program" || bad "desktop is missing /usr/bin/smechdesktop-desktop"
    dep "$G" | grep -q 'smechdesktop-desktop' && ok "generic depends on the desktop" || bad "generic does not depend on smechdesktop-desktop"
    dep "$G" | grep -q 'swaybg' && bad "generic still depends on swaybg" || ok "generic no longer depends on swaybg"
else
    bad "missing smechdesktop-desktop .deb in $dir"
fi

C=$(ls "$dir"/smechdesktop-decoration_*.deb 2>/dev/null | head -1)
if [ -n "$C" ]; then
    ok "built: $(basename "$C")"
    list "$C" | grep -q 'org.kde.kdecoration3/org.smechdesktop.decoration.so$' && ok "decoration ships its plugin" || bad "decoration plugin missing"
    dep "$G" | grep -q 'smechdesktop-decoration' && ok "generic depends on the decoration" || bad "generic does not depend on the decoration"
else
    bad "missing smechdesktop-decoration .deb in $dir"
fi

t=$(mktemp -d); dpkg-deb -x "$G" "$t/g"; dpkg-deb -x "$B" "$t/b"
brand="$t/g/usr/libexec/smechdesktop/smechdesktop-brand"; gx="$t/g/usr/share/smechdesktop/xdg"; bx="$t/b/usr/share/smechdesktop/xdg"
v=$(env XDG_CONFIG_HOME=/nonexistent XDG_CONFIG_DIRS="$gx" "$brand" StartIcon start-here)
[ "$v" = start-here ] && ok "generic alone: start icon is the neutral '$v'" || bad "generic alone start icon: '$v'"
v=$(env XDG_CONFIG_HOME=/nonexistent XDG_CONFIG_DIRS="$gx:$bx" "$brand" StartIcon start-here)
[ "$v" = smechdesktop-mascot ] && ok "generic + branded: start icon is '$v'" || bad "branded start icon: '$v'"
g=$(env XDG_CONFIG_HOME=/nonexistent XDG_CONFIG_DIRS="$gx" "$brand" BackgroundColor '#2b2f36')
b=$(env XDG_CONFIG_HOME=/nonexistent XDG_CONFIG_DIRS="$gx:$bx" "$brand" BackgroundColor '#2b2f36')
[ "$g" != "$b" ] && ok "background color differs: generic $g, branded $b" || bad "background color is the same ($g)"
rm -rf "$t"
[ "$fail" = 0 ] && echo "ALL PACKAGE CHECKS PASSED" || echo "SOME CHECKS FAILED"
exit "$fail"
