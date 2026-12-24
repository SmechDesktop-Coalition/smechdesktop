<!--
SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
SPDX-License-Identifier: GPL-3.0-or-later
-->

# Real-hardware test before a release

The automated tests run in a nested, headless session. Run this on a physical machine with Ubuntu 26.04, from a
package install, and note the machine, GPU and anything that fails.

| # | Check | Passes when |
|---|---|---|
| 1 | Log in from the display manager | the SmechDesktop session starts; no crash dialog |
| 2 | Wallpaper and icons | drawn on every monitor, sharp at the chosen scale |
| 3 | Desktop right-click | the menu opens; new folder, change wallpaper and fit work |
| 4 | SmechBar | one per monitor, tray only on the main one; start menu opens |
| 5 | Windows | title bar buttons work; snapping and Alt+Tab work |
| 6 | Files | browse, copy, move to Trash, restore, open a USB stick |
| 7 | Settings, Display page | change a mode; it reverts by itself if not confirmed |
| 8 | Lock, idle, suspend and resume | the screen locks and unlocks; monitors come back |
| 9 | Sound, network, notifications | tray icons work; a notification appears |
| 10 | Log out and log in again | settings and icon positions are kept |
