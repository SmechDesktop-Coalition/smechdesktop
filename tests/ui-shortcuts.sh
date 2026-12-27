#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
# Runs the shortcut tests against a kglobalacceld on a private bus with a throwaway home.
# Usage: tests/ui-shortcuts.sh <settings build directory>
set -eu
build=$1
here=$(dirname "$(readlink -f "$0")")
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/config" "$tmp/data"
cp "$here/../config/xdg/kglobalshortcutsrc" "$tmp/config/"
daemon=$(ls /usr/lib/*/libexec/kglobalacceld /usr/libexec/kglobalacceld 2>/dev/null | head -n 1)
[ -n "$daemon" ] || { echo "kglobalacceld is not installed" >&2; exit 1; }
env HOME="$tmp" XDG_CONFIG_HOME="$tmp/config" XDG_DATA_HOME="$tmp/data" QT_QPA_PLATFORM=offscreen \
    SMECHDESKTOP_TEST_DAEMON=1 dbus-run-session -- sh -c '
    "$1" >/dev/null 2>&1 & pid=$!
    sleep 2
    "$2/tst_shortcuts"; status=$?
    kill "$pid"
    exit $status' sh "$daemon" "$build"
