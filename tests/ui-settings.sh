#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#
# UI test for smechdesktop-settings: runs the installed app in a nested SmechDesktop session (headless sway hosting
# KWin, the rig of SmechBar's UI tests), clicks through it, and checks what lands on disk and in the session.
#
#   tests/ui-settings.sh
#
# Needs: the packages smechdesktop-generic, smechdesktop-settings and smechbar installed, sway, grim, ImageMagick,
# dbus-monitor, and the harness and pointer helper of SmechBar's tests (set SMECHBAR_HARNESS to its harness.sh; build the
# helper with `make tests WLR_VPTR_XML=... ` in smechbar/wayland).  The pointer coordinates are those of this rig (host
# display 1600x900, the settings window at its default size), so they are only valid here.
# The test uses its own configuration directory; the real ~/.config is not touched.
HARNESS=${SMECHBAR_HARNESS:-$(dirname "$(readlink -f "$0")")/../../smechbar/wayland/tests/harness.sh}
[ -r "$HARNESS" ] || { echo "skip: SmechBar's UI test harness not found (set SMECHBAR_HARNESS to its harness.sh)"; exit 0; }
command -v smechdesktop-settings >/dev/null || { echo "skip: smechdesktop-settings is not installed"; exit 0; }

export OUT=${OUT:-/tmp/settings-ui}
# shellcheck disable=SC1090
. "$HARNESS"
export XDG_CONFIG_HOME=$OUT/config
CFG=$XDG_CONFIG_HOME

pkill -f /usr/bin/smechdesktop-settings 2>/dev/null
rm -rf "$CFG" "$OUT"/*.png "$OUT"/*.log "$OUT"/*.txt
mkdir -p "$CFG/smechbar"
printf '# my own note\nlabels=false\nexperimental=1\n' > "$CFG/smechbar/smechbar.conf"
printf '[Windows]\nFocusPolicy=ClickToFocus\nKeepMe=yes\n\n[Desktops]\nNumber=4\n' > "$CFG/kwinrc"
cp "$CFG/smechbar/smechbar.conf" "$OUT/bar.conf.original"

rig_up 600
BAR_BEFORE=$(pgrep -x smechbar | head -1)
pointer_up
setsid "$RIGRUN" /usr/bin/smechdesktop-settings > "$OUT/settings.log" 2>&1 &
sleep 6
rig_shot "$OUT/start.png"

echo "taskbar page:"
check "the settings window is running" pgrep -f /usr/bin/smechdesktop-settings
say "abs 1231 411" 1; say "click" 2                       # switch: text labels on
rig_shot "$OUT/pending.png"
check "nothing is written before Apply" cmp -s "$CFG/smechbar/smechbar.conf" "$OUT/bar.conf.original"
say "abs 1112 735" 1; say "click" 4                       # Apply
rig_shot "$OUT/applied.png"
check "labels=true is written" grep -qx 'labels=true' "$CFG/smechbar/smechbar.conf"
check "the user's comment survives" grep -qx '# my own note' "$CFG/smechbar/smechbar.conf"
check "an unknown key survives" grep -qx 'experimental=1' "$CFG/smechbar/smechbar.conf"
BAR_AFTER=$(pgrep -x smechbar | head -1)
check "the bar was restarted" test -n "$BAR_AFTER" -a "$BAR_AFTER" != "$BAR_BEFORE"

echo "windows page:"
. "$OUT/env"
dbus-monitor --session "interface='org.kde.KWin',member='reconfigure'" > "$OUT/dbus.log" 2>&1 &
MON=$!
dbus-monitor --session "interface='org.kde.kconfig.notify'" > "$OUT/notify.log" 2>&1 &
NMON=$!
notify() { gdbus call --session --dest org.freedesktop.Notifications --object-path /org/freedesktop/Notifications \
    --method org.freedesktop.Notifications.Notify -- fx 0 '' "$1" '' '[]' '{}' -1 >/dev/null; }
shown() { makoctl list 2>/dev/null | grep -c '^Notification'; }
sleep 1
say "abs 400 312" 1; say "click" 2                        # sidebar: Windows
say "abs 1246 481" 1; say "click" 1                       # virtual desktops: 4 -> 5
say "abs 1231 537" 1; say "click" 2                       # blur: off
say "abs 1112 735" 1; say "click" 4                       # Apply
rig_shot "$OUT/windows-applied.png"
check "the desktop count is 5" grep -qx 'Number=5' "$CFG/kwinrc"
check "blur is switched off" grep -qx 'blurEnabled=false' "$CFG/kwinrc"
check "an unmanaged key in kwinrc survives" grep -qx 'KeepMe=yes' "$CFG/kwinrc"
check "KWin was asked to reload exactly once" test "$(grep -c 'member=reconfigure' "$OUT/dbus.log")" = 1
sleep 1
check "KWin now has 5 virtual desktops" bash -c "gdbus call --session --dest org.kde.KWin --object-path /VirtualDesktopManager --method org.freedesktop.DBus.Properties.Get org.kde.KWin.VirtualDesktopManager count | grep -q '5'"

echo "input page:"
say "abs 400 415" 1; say "click" 2                        # sidebar: Input
say "abs 1246 511" 1; say "click" 1                       # cursor size: 24 -> 32
say "abs 1112 735" 1; say "click" 4                       # Apply
rig_shot "$OUT/input-applied.png"
check "the cursor size is 32" grep -qx 'cursorSize=32' "$CFG/kcminputrc"
check "KWin was asked to reload a second time" test "$(grep -c 'member=reconfigure' "$OUT/dbus.log")" = 2
check "the app sent KDE's change notification for the cursor file (path /kcminputrc)" grep -aq 'path=/kcminputrc; interface=org.kde.kconfig.notify; member=ConfigChanged' "$OUT/notify.log"
check "the notification names the group and the key (Mouse, cursorSize)" bash -c "grep -a -A8 'path=/kcminputrc' '$OUT/notify.log' | grep -aq 'string \"Mouse\"' && grep -a -A12 'path=/kcminputrc' '$OUT/notify.log' | grep -aq 'array of bytes \"cursorSize\"'"

echo "session page:"
notify "control"; sleep 0.5; SHOWN_AT_START=$(shown); sleep 2.5; SHOWN_AFTER=$(shown); makoctl dismiss --all 2>/dev/null
check "with the default 6 seconds a notification is still shown after 2.5 s" test "$SHOWN_AT_START" = 1 -a "$SHOWN_AFTER" = 1
say "abs 400 505" 1; say "click" 2                        # sidebar: Session
say "abs 1246 276" 1; say "click" 1                       # lock after: 10 -> 11 minutes
for i in 1 2 3 4 5; do say "abs 1246 400" 0.4; say "click" 0.4; done   # notifications: 6 -> 1 second
say "abs 1112 735" 1; say "click" 4                       # Apply
rig_shot "$OUT/session-applied.png"
check "the lock timeout is written as a startup entry" grep -q 'timeout 660 ' "$CFG/autostart/smechdesktop-idle.desktop"
check "the screen lock timer runs with the new 660 seconds" bash -c "pgrep -af swayidle | grep -q 'timeout 660'"
check "the notification setting is written (1000 ms) and the packaged styling is kept" bash -c "grep -qx 'default-timeout=1000' '$CFG/mako/config' && grep -q '^background-color=' '$CFG/mako/config'"
notify "after"; sleep 0.5; AFTER_START=$(shown); sleep 2.5; AFTER_LATER=$(shown)
check "after the change a notification disappears within 2.5 s (mako reloaded)" test "$AFTER_START" = 1 -a "$AFTER_LATER" = 0
check "the startup entry is complete (type, name and command)" test "$(grep -cE '^(Type|Name|Exec)=' "$CFG/autostart/smechdesktop-idle.desktop")" = 3
kill "$MON" "$NMON" 2>/dev/null
check "no temporary files are left" test -z "$(find "$CFG" -name '*.tmp*' -o -name '*.new')"

pkill -f /usr/bin/smechdesktop-settings 2>/dev/null; pkill -x vptr 2>/dev/null
finish
