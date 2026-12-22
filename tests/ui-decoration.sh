#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#
# UI test of the SmechDesktop window decoration in the nested rig (host display 1600x900).  The plugin must be
# installed, and smechdesktop-settings is used as the test window.
HARNESS=${SMECHBAR_HARNESS:-$(dirname "$(readlink -f "$0")")/../../smechbar/wayland/tests/harness.sh}
[ -r "$HARNESS" ] || { echo "skip: SmechBar's UI test harness not found (set SMECHBAR_HARNESS to its harness.sh)"; exit 0; }
APP=$(command -v smechdesktop-settings) || { echo "skip: smechdesktop-settings is not installed"; exit 0; }
export OUT=${OUT:-/tmp/deco-ui}
# shellcheck disable=SC1090
. "$HARNESS"
export XDG_CONFIG_HOME=$OUT/config
rm -rf "$XDG_CONFIG_HOME" "$OUT"/*.png
mkdir -p "$XDG_CONFIG_HOME"
printf '[org.kde.kdecoration2]\nlibrary=org.smechdesktop.decoration\ntheme=\nButtonsOnLeft=\nButtonsOnRight=IAX\n' > "$XDG_CONFIG_HOME/kwinrc"

rig_up 300
pointer_up
setsid "$RIGRUN" "$APP" > "$OUT/app.log" 2>&1 &
sleep 7
rig_shot "$OUT/window.png"
# KWin has file capabilities, so its memory map cannot be read; ask it which decoration it runs instead.
loaded() {
    . "$OUT/env"
    gdbus call --session --dest org.kde.KWin --object-path /KWin --method org.kde.KWin.supportInformation |
        grep -q 'org.smechdesktop.decoration'
}
check "KWin uses our decoration" loaded

shortcut() {
    . "$OUT/env"
    gdbus call --session --dest org.kde.kglobalaccel --object-path /component/kwin \
        --method org.kde.kglobalaccel.Component.invokeShortcut "$1" >/dev/null 2>&1
    sleep 2
}
shortcut "Window Maximize"
rig_shot "$OUT/max.png"
# Maximized, the three buttons are 32x32 squares at the right edge of the title bar: close, maximize, minimize.
CLOSE_X=1582 MAX_X=1550 MIN_X=1518 Y=41
say "abs $CLOSE_X $Y" 2; rig_shot "$OUT/hover.png"
red() { pixel "$OUT/hover.png" $((CLOSE_X - 12)) $Y | grep -q '(229,72,77)'; }
check "close turns red under the pointer" red
for b in $MIN_X $MAX_X; do
    say "abs $b $Y" 1; rig_shot "$OUT/hover-$b.png"
    check "button at x=$b turns white under the pointer" bash -c "convert '$OUT/hover-$b.png' -format '%[pixel:p{$((b - 12)),$Y}]' info: | grep -qE 'white|\(255,255,255\)'"
done
say "abs $CLOSE_X $Y" 1
# Sharp corners: the pixel just inside the square's corner carries the highlight (a rounded one would not).
rig_shot "$OUT/hover.png"
check "the close highlight is a sharp square" bash -c "convert '$OUT/hover.png' -format '%[pixel:p{$((CLOSE_X - 15)),$((Y - 15))}]' info: | grep -q '(229,72,77)'"
# A button is there when its 14x14 center differs from the empty title bar beside it.
drawn() { [ "$(convert "$1" -crop "14x14+$(($2 - 7))+$((Y - 7))" +repage -format '%k' info:)" -gt 1 ]; }
for f in max hover; do
    check "minimize is drawn ($f)" drawn "$OUT/$f.png" $MIN_X
    check "the square button is drawn ($f)" drawn "$OUT/$f.png" $MAX_X
done

say "abs $MIN_X $Y" 1; say "click" 3; rig_shot "$OUT/min.png"
check "minimize hides the window" bash -c "[ \"\$(convert '$OUT/max.png' -format '%[pixel:p{800,400}]' info:)\" != \"\$(convert '$OUT/min.png' -format '%[pixel:p{800,400}]' info:)\" ]"
say "abs 150 870" 1; say "click" 3; rig_shot "$OUT/restored.png"          # its button on the taskbar
say "abs $MAX_X $Y" 1; say "click" 3; rig_shot "$OUT/unmax.png"
check "the maximize button restores the window" bash -c "! compare -metric AE '$OUT/restored.png' '$OUT/unmax.png' null: 2>/dev/null"
shortcut "Window Maximize"
say "abs $CLOSE_X $Y" 1; say "click" 3
# [s] keeps pgrep from matching the shell that runs this very check.
check "close ends the app" bash -c "! pgrep -f '[s]mechdesktop-settings' >/dev/null"

pkill -f "$APP"; pkill -f /usr/bin/kwin_wayland; pkill -f /usr/lib/kwin-smechdesktop; pkill -x sway; pkill -x vptr
finish
