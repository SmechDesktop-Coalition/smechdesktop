<!--
SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
SPDX-License-Identifier: GPL-3.0-or-later
-->

# Setting the default wallpaper and branding without a GUI

For a distribution flavor, an image build or an administrator. No running session is needed.

Ship `/etc/xdg/smechdesktop-branding.conf` (from a package, or written by the installer or image recipe):

```
Wallpaper=/usr/share/backgrounds/example.png
WallpaperMode=fill
BackgroundColor=#2c001e
StartIcon=example-logo
```

Search order for each key, first value found wins:

1. the user's `~/.config/smechdesktop-branding.conf`
2. the other `XDG_CONFIG_DIRS` entries, normally `/etc/xdg`
3. the packaged `/usr/share/smechdesktop/xdg` (from `smechdesktop-branded`)

So a key in `/etc/xdg` overrides the packaged default, keys you leave out keep it, and users can still change it.
A flavor that must not carry Smech branding should not install `smechdesktop-branded` at all.

This covers the keys in `smechdesktop-branding.conf`. The KDE color scheme (`kdeglobals`) follows KDE's normal
directory order, where the packaged file wins over `/etc/xdg`; to change it, do not install `smechdesktop-branded`.
