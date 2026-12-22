#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#
# UI test for smechdesktop-files in the nested rig of SmechBar's UI tests.
#   FILES=path/to/smechdesktop-files tests/ui-files.sh
# Coordinates belong to this rig (host display 1600x900, window at its default size).
HARNESS=${SMECHBAR_HARNESS:-$HOME/smechbar/wayland/tests/harness.sh}
[ -r "$HARNESS" ] || { echo "skip: SmechBar's UI test harness not found"; exit 0; }
FILES=${FILES:-/usr/bin/smechdesktop-files}
[ -x "$FILES" ] || { echo "skip: smechdesktop-files not found"; exit 0; }

export OUT=${OUT:-/tmp/files-ui}
# shellcheck disable=SC1090
. "$HARNESS"
export XDG_CONFIG_HOME=$OUT/config XDG_DATA_HOME=$OUT/data
S=$OUT/sample
rm -rf "$XDG_CONFIG_HOME" "$XDG_DATA_HOME" "$S" "$OUT"/*.png "$OUT"/*.log
mkdir -p "$XDG_CONFIG_HOME" "$XDG_DATA_HOME" "$S/Projects" "$S/Holiday photos"
printf 'hello\n' > "$S/notes.txt"
printf '#!/bin/sh\n' > "$S/build.sh"
printf 'a,b\n1,2\n' > "$S/table.csv"
printf 'inside\n' > "$S/Projects/plan.txt"
convert -size 160x100 gradient:'#2266cc-#ffaa33' "$S/sunset.png"

rig_up 300
pointer_up
setsid "$RIGRUN" "$FILES" "$S" > "$OUT/files.log" 2>&1 &
sleep 6
rig_shot "$OUT/icons.png"
check "the file manager is running" pgrep -f "smechdesktop-files $S"

say "abs 679 230" 0.5; say "click" 0.1; say "click" 2       # open Projects
rig_shot "$OUT/inside.png"
say "abs 531 150" 0.5; say "click" 2                        # back
say "abs 895 230" 0.5; say "rclick" 2                       # menu of notes.txt
rig_shot "$OUT/menu.png"
say "abs 700 600" 0.5; say "click" 1                        # close it
say "abs 1194 150" 0.5; say "click" 2                       # list view
rig_shot "$OUT/list.png"
say "abs 800 600" 0.5; say "rclick" 2                       # the folder's menu
rig_shot "$OUT/folder-menu.png"
check "nothing changed on disk" test -f "$S/notes.txt" -a -d "$S/Projects"
finish
