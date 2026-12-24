#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#
# UI test for smechdesktop-desktop in the nested rig of SmechBar's UI tests (headless sway hosting KWin).
#
#   DESKTOP=path/to/smechdesktop-desktop tests/ui-desktop.sh
#   SCALE=2 ... tests/ui-desktop.sh      # the same surface on a scale-2 output
#   SCREENS=2 ... tests/ui-desktop.sh    # two outputs: one change reaches both
#
# Coordinates belong to this rig (host display 1600x900).  Uses its own configuration and Desktop directories.
HARNESS=${SMECHBAR_HARNESS:-$(dirname "$(readlink -f "$0")")/../../smechbar/wayland/tests/harness.sh}
[ -r "$HARNESS" ] || { echo "skip: SmechBar's UI test harness not found (set SMECHBAR_HARNESS to its harness.sh)"; exit 0; }
DESKTOP=${DESKTOP:-/usr/bin/smechdesktop-desktop}
[ -x "$DESKTOP" ] || { echo "skip: smechdesktop-desktop not found"; exit 0; }

export OUT=${OUT:-/tmp/desktop-ui}
# shellcheck disable=SC1090
. "$HARNESS"
export XDG_CONFIG_HOME=$OUT/config SMECHDESKTOP_DESKTOP_DIR=$OUT/Desktop
rm -rf "$XDG_CONFIG_HOME" "$SMECHDESKTOP_DESKTOP_DIR" "$OUT"/*.png "$OUT"/*.log
mkdir -p "$XDG_CONFIG_HOME" "$SMECHDESKTOP_DESKTOP_DIR"
convert -size 64x64 xc:'#00aa44' "$OUT/green.png"
convert -size 64x64 xc:'#cc2222' "$OUT/red.png"
printf 'Wallpaper=%s\n' "$OUT/green.png" > "$XDG_CONFIG_HOME/smechdesktop-branding.conf"

# SCALE=2 puts the host output at scale 2, which the nested KWin follows.
if [ "${SCALE:-1}" = 2 ]; then
    export RIG_AFTER_SWAY='SWAYSOCK=$(ls $XDG_RUNTIME_DIR/sway-ipc.*) swaymsg output HEADLESS-1 scale 2 >/dev/null'
fi
if [ "${SCREENS:-1}" = 2 ]; then
    export RIG_AFTER_SWAY='export SMECHDESKTOP_KWIN_ARGS="--width 640 --height 360 --output-count 2"'
fi
rig_up 300
pkill -x swaybg
pointer_up
setsid "$RIGRUN" "$DESKTOP" > "$OUT/desktop.log" 2>&1 &
sleep 5
rig_shot "$OUT/start.png"
at() { pixel "$1" 800 300; }
is() { case "$(at "$1")" in *"$2"*) return 0 ;; *) return 1 ;; esac; }

check "the desktop is running" pgrep -f smechdesktop-desktop
# (800,300) is the border between the two windows when there are two outputs.
[ "${SCREENS:-1}" = 2 ] || check "the wallpaper is drawn" is "$OUT/start.png" '(0,170,68)'

if [ "${SCREENS:-1}" = 2 ]; then
    # sway puts the two output windows side by side; sample one point on each.
    both() { [ "$(pixel "$1" 300 300)" = "$(pixel "$1" 1100 300)" ] && pixel "$1" 300 300 | grep -q "$2"; }
    # KWin keeps the old positions when the host resizes the two windows, so place the outputs side by side.
    . "$OUT/env"; WAYLAND_DISPLAY=wayland-0 kscreen-doctor output.1.position.0,0 output.2.position.796,0 > "$OUT/kd.log" 2>&1
    sleep 3; rig_shot "$OUT/start.png"
    check "both screens show the wallpaper" both "$OUT/start.png" '(0,170,68)'
    . "$OUT/env"
    gdbus call --session --dest org.smechdesktop.Desktop --object-path /org/smechdesktop/Desktop \
        --method org.smechdesktop.Desktop.setWallpaper "$OUT/red.png" > "$OUT/dbus.log" 2>&1
    sleep 2; rig_shot "$OUT/two-red.png"
    check "one action changes the wallpaper on both screens" both "$OUT/two-red.png" '(204,34,34)'
    pkill -f smechdesktop-desktop; pkill -f /usr/bin/kwin_wayland; pkill -x sway; pkill -x vptr
    finish
    exit 0
fi

if [ "${SCALE:-1}" = 2 ]; then
    say "abs 500 300" 1; say "rclick" 2; rig_shot "$OUT/scale2-menu.png"
    # (850,600) is wallpaper beside a 1x menu and inside a 2x menu.
    check "at scale 2 the menu is drawn twice as large" bash -c "! convert '$OUT/scale2-menu.png' -format '%[pixel:p{850,600}]' info:- | grep -q '(0,170,68)'"
    pkill -f smechdesktop-desktop; pkill -f /usr/bin/kwin_wayland; pkill -x sway; pkill -x vptr
    finish
    exit 0
fi

. "$OUT/env"
gdbus call --session --dest org.smechdesktop.Desktop --object-path /org/smechdesktop/Desktop \
    --method org.smechdesktop.Desktop.setWallpaper "$OUT/red.png" > "$OUT/dbus.log" 2>&1
sleep 2; rig_shot "$OUT/dbus.png"
check "setWallpaper over D-Bus changes the picture" is "$OUT/dbus.png" '(204,34,34)'
check "and is saved" grep -qx "Wallpaper=$OUT/red.png" "$XDG_CONFIG_HOME/smechdesktop-branding.conf"

printf 'BackgroundColor=#2244cc\n' > "$XDG_CONFIG_HOME/smechdesktop-branding.conf.tmp"
mv "$XDG_CONFIG_HOME/smechdesktop-branding.conf.tmp" "$XDG_CONFIG_HOME/smechdesktop-branding.conf"
printf 'Wallpaper=%s\n' /nonexistent >> "$XDG_CONFIG_HOME/smechdesktop-branding.conf"
sleep 2; rig_shot "$OUT/color.png"
check "editing the file reloads it (plain color)" is "$OUT/color.png" '(34,68,204)'

say "abs 400 400" 2
rig_shot "$OUT/no-cursor.png"
. "$OUT/env"; WAYLAND_DISPLAY=$HOSTDISPLAY grim -c "$OUT/cursor.png"
check "a mouse cursor is shown over the desktop" bash -c "! compare -metric AE -extract 40x40+395+395 '$OUT/no-cursor.png' '$OUT/cursor.png' null: 2>/dev/null"

say "abs 500 300" 1; say "rclick" 2
rig_shot "$OUT/menu.png"
check "right-click opens a menu" bash -c "! compare -metric AE '$OUT/color.png' '$OUT/menu.png' null: 2>/dev/null"

say "abs 541 314" 1; say "click" 2                        # New folder
check "New folder creates a folder" test -d "$SMECHDESKTOP_DESKTOP_DIR/New folder"
say "abs 500 300" 1; say "rclick" 2
say "abs 547 342" 1; say "click" 2                        # New text file
check "New text file creates a file" test -f "$SMECHDESKTOP_DESKTOP_DIR/New file.txt"

# Icons: cell (0,0) is centered at host (58,85), cells are 96x104.  Home first, then "New folder" (folders first).
L=$XDG_CONFIG_HOME/smechdesktop-desktop-layout.json
cell() { python3 -c 'import json,sys; c=json.load(open(sys.argv[1])).get(sys.argv[2]); print("%d,%d" % tuple(c) if c else "-")' "$L" "$1"; }
say "abs 900 100" 1; rig_shot "$OUT/icons.png"
say "abs 58 189" 1; say "down" 0.3; say "abs 200 189" 0.3; say "abs 442 189" 0.5; say "up" 2
check "dragging an icon saves its new cell" test "$(cell 'New folder')" = "4,1"
rig_shot "$OUT/dragged.png"
say "abs 442 189" 1; say "rclick" 2; rig_shot "$OUT/icon-menu.png"
say "abs 505 283" 1; say "click" 3                        # Move to Trash
check "Move to Trash removes the folder" test ! -e "$SMECHDESKTOP_DESKTOP_DIR/New folder"
rig_shot "$OUT/trashed.png"

pkill -f smechdesktop-desktop; pkill -f /usr/bin/kwin_wayland; pkill -x sway; pkill -x vptr
finish
